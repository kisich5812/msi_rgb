#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <hidapi/hidapi.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

#define MSI_VID 0x1462
#define MSI_PID 0x1563

#define REPORT_ID          0x02
#define DEFAULT_BRIGHTNESS 0x0a
#define MAX_COLORS         7

enum msi_mode {
    MODE_OFF    = 0x00,
    MODE_STEADY = 0x01,
    MODE_BREATH = 0x02,
    MODE_SHIFT  = 0x05
};

enum msi_speed {
    SPEED_SLOW   = 0x00,
    SPEED_MEDIUM = 0x01,
    SPEED_FAST   = 0x02
};

typedef struct __attribute__((packed)) {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_t;

typedef struct __attribute__((packed)) {
    uint8_t report_id;         /* Байт 0: 0x02 (Feature Report ID) */
    uint8_t reserved;          /* Байт 1: 0x00 */
    uint8_t mode;              /* Байт 2: режим работы */
    uint8_t speed;             /* Байт 3: скорость (0..2) */
    uint8_t brightness;        /* Байт 4: яркость */
    uint8_t color_count;       /* Байт 5: число активных цветов (1 или 7) */
    rgb_t   colors[MAX_COLORS];/* Байты 6..26: палитра до 7 цветов */
    uint8_t padding[37];       /* Байты 27..63: нулевой паддинг */
} msi_rgb_packet_t;

_Static_assert(sizeof(msi_rgb_packet_t) == 64, "Packet size must be 64 bytes");

/* Дефолтная радуга из дампа Mystic Light */
static const rgb_t DEFAULT_RAINBOW[MAX_COLORS] = {
    {0xff, 0x00, 0x00}, /* Красный */
    {0xff, 0x50, 0x00}, /* Оранжевый */
    {0xff, 0xff, 0x00}, /* Жёлтый */
    {0x00, 0xff, 0x00}, /* Зелёный */
    {0x00, 0x00, 0xff}, /* Синий */
    {0x96, 0x00, 0xff}, /* Фиолетовый */
    {0xff, 0x00, 0xff}  /* Пурпурный */
};

static void print_usage(const char *prog) {
    fprintf(stderr,
            "Использование:\n"
            "  %s [опции] off\n"
            "  %s [опции] steady <RRGGBB>\n"
            "  %s [опции] breath <RRGGBB> [slow|medium|fast]\n"
            "  %s [опции] shift [slow|medium|fast]\n\n"
            "Опции:\n"
            "  -s <0|1|2|slow|medium|fast>  Скорость эффекта (по умолчанию: slow)\n"
            "  -b <0..10>                   Байт яркости (по умолчанию: 10)\n"
            "  -v                           Вывести отправляемый 64-байтный пакет в HEX\n"
            "  -h                           Показать справку\n",
            prog, prog, prog, prog);
}

static bool parse_hex_color(const char *str, rgb_t *out) {
    if (str[0] == '#') {
        str++;
    }
    if (strlen(str) != 6) {
        return false;
    }
    for (int i = 0; i < 6; i++) {
        if (!isxdigit((unsigned char)str[i])) {
            return false;
        }
    }
    unsigned long val = strtoul(str, NULL, 16);
    out->r = (uint8_t)((val >> 16) & 0xFF);
    out->g = (uint8_t)((val >> 8) & 0xFF);
    out->b = (uint8_t)(val & 0xFF);
    return true;
}

static bool parse_speed(const char *str, uint8_t *out) {
    if (strcmp(str, "0") == 0 || strcmp(str, "slow") == 0) {
        *out = SPEED_SLOW;
        return true;
    }
    if (strcmp(str, "1") == 0 || strcmp(str, "med") == 0 || strcmp(str, "medium") == 0) {
        *out = SPEED_MEDIUM;
        return true;
    }
    if (strcmp(str, "2") == 0 || strcmp(str, "fast") == 0) {
        *out = SPEED_FAST;
        return true;
    }
    return false;
}

static bool parse_brightness(const char *str, uint8_t *out) {
    char *end = NULL;
    long val = strtol(str, &end, 10);
    if (end == str || *end != '\0' || val < 0 || val > 10) {
        return false;
    }
    *out = (uint8_t)val;
    return true;
}

static void print_packet_hex(const msi_rgb_packet_t *pkt) {
    const uint8_t *raw = (const uint8_t *)pkt;
    printf("Отправка Feature Report (64 байта):\n");
    for (size_t i = 0; i < sizeof(*pkt); i++) {
        printf("%02x%c", raw[i], ((i + 1) % 16 == 0) ? '\n' : ' ');
    }
}

static int send_packet(const msi_rgb_packet_t *pkt) {
    if (hid_init() != 0) {
        fprintf(stderr, "Ошибка: не удалось инициализировать libhidapi.\n");
        return 1;
    }

    hid_device *dev = hid_open(MSI_VID, MSI_PID, NULL);
    if (!dev) {
        const wchar_t *err = hid_error(NULL);
        fprintf(stderr,
                "Ошибка: не удалось открыть устройство %04x:%04x (%ls).\n"
                "Проверьте права доступа к /dev/hidraw* (правило udev или запуск через sudo).\n",
                MSI_VID, MSI_PID, err ? err : L"устройство не найдено или нет прав");
        hid_exit();
        return 1;
    }

    int written = hid_send_feature_report(dev, (const unsigned char *)pkt, sizeof(*pkt));
    if (written < 0) {
        const wchar_t *err = hid_error(dev);
        fprintf(stderr, "Ошибка отправки команды: %ls\n", err ? err : L"неизвестная ошибка");
        hid_close(dev);
        hid_exit();
        return 1;
    }

    if (written != (int)sizeof(*pkt)) {
        fprintf(stderr, "Предупреждение: отправлено %d байт вместо %zu.\n", written, sizeof(*pkt));
    }

    hid_close(dev);
    hid_exit();
    return 0;
}

int main(int argc, char **argv) {
    uint8_t speed = SPEED_SLOW;
    uint8_t brightness = DEFAULT_BRIGHTNESS;
    bool verbose = false;

    int opt;
    while ((opt = getopt(argc, argv, "s:b:vh")) != -1) {
        switch (opt) {
            case 's':
                if (!parse_speed(optarg, &speed)) {
                    fprintf(stderr, "Некорректная скорость: %s\n", optarg);
                    return 1;
                }
                break;
            case 'b':
                if (!parse_brightness(optarg, &brightness)) {
                    fprintf(stderr, "Некорректная яркость (нужно 0..10): %s\n", optarg);
                    return 1;
                }
                break;
            case 'v':
                verbose = true;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    if (optind >= argc) {
        print_usage(argv[0]);
        return 1;
    }

    msi_rgb_packet_t pkt;
    memset(&pkt, 0, sizeof(pkt));
    pkt.report_id = REPORT_ID;
    pkt.brightness = brightness;
    memcpy(pkt.colors, DEFAULT_RAINBOW, sizeof(DEFAULT_RAINBOW));

    const char *mode_arg = argv[optind];

    if (strcmp(mode_arg, "off") == 0) {
        pkt.mode = MODE_OFF;
        pkt.speed = SPEED_SLOW;
        pkt.color_count = 1;

    } else if (strcmp(mode_arg, "steady") == 0) {
        if (optind + 1 >= argc) {
            fprintf(stderr, "Для режима steady укажите цвет (например, ff0000).\n");
            return 1;
        }
        if (!parse_hex_color(argv[optind + 1], &pkt.colors[0])) {
            fprintf(stderr, "Некорректный HEX-цвет: %s\n", argv[optind + 1]);
            return 1;
        }
        pkt.mode = MODE_STEADY;
        pkt.speed = SPEED_SLOW;
        pkt.color_count = 1;

    } else if (strcmp(mode_arg, "breath") == 0) {
        if (optind + 1 >= argc) {
            fprintf(stderr, "Для режима breath укажите цвет (например, 0000ff).\n");
            return 1;
        }
        if (!parse_hex_color(argv[optind + 1], &pkt.colors[0])) {
            fprintf(stderr, "Некорректный HEX-цвет: %s\n", argv[optind + 1]);
            return 1;
        }
        if (optind + 2 < argc && !parse_speed(argv[optind + 2], &speed)) {
            fprintf(stderr, "Некорректная скорость: %s\n", argv[optind + 2]);
            return 1;
        }
        pkt.mode = MODE_BREATH;
        pkt.speed = speed;
        pkt.color_count = 1;

    } else if (strcmp(mode_arg, "shift") == 0) {
        if (optind + 1 < argc && !parse_speed(argv[optind + 1], &speed)) {
            fprintf(stderr, "Некорректная скорость: %s\n", argv[optind + 1]);
            return 1;
        }
        pkt.mode = MODE_SHIFT;
        pkt.speed = speed;
        pkt.color_count = MAX_COLORS;

    } else {
        fprintf(stderr, "Неизвестный режим: %s\n", mode_arg);
        print_usage(argv[0]);
        return 1;
    }

    if (verbose) {
        print_packet_hex(&pkt);
    }

    return send_packet(&pkt);
}
