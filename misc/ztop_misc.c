#include <stdint.h>
#include <stdio.h>

void print_hex_dump(const char *prefix, const void *ptr, size_t len)
{
    const unsigned char *data = (const unsigned char *)ptr;
    size_t offset = 0;

    while (offset < len) {
        // 打印前缀和偏移地址
        if (prefix) printf("%s", prefix);
        printf("%08zX: ", offset);
        // 打印十六进制字节
        for (int i = 0; i < 16; i++) {
            if (offset + i < len) {
                printf("%02X ", data[offset + i]);
            } else {
                printf("   "); // 对齐用空格
            }
            
            // 在第8字节后添加额外空格
            if (i == 7) printf(" ");
        }

        printf(" "); // 十六进制和ASCII之间的分隔

        // 打印ASCII字符
        for (int i = 0; i < 16; i++) {
            if (offset + i >= len) break;

            unsigned char c = data[offset + i];
            printf("%c", isprint(c) ? c : '.');
        }

        printf("\n");
        offset += 16;
    }
}


