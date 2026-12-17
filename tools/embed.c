/* Host utility: preserve every byte, including LF or CRLF, without a trailing NUL. */
#include <stdio.h>
int main(int argc, char **argv)
{
    if (argc != 3) return 1;
    FILE *input = fopen(argv[1], "rb");
    if (!input) { perror(argv[1]); return 1; }
    FILE *out = fopen(argv[2], "w");
    if (!out) { perror(argv[2]); fclose(input); return 1; }
    fputs("static const unsigned char game_script[] = {\n", out);
    int c;
    unsigned n = 0;
    while ((c = fgetc(input)) != EOF) {
        fprintf(out, "%d,", c);
        if (++n % 20 == 0) fputc('\n', out);
    }
    fputs("\n};\n", out);
    int failed = !n || ferror(input) || ferror(out);
    fclose(input);
    if (fclose(out) || failed) {
        remove(argv[2]);
        return 1;
    }
    return 0;
}
