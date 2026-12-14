#include "search.h"
#include <stdlib.h>
#include <stdint.h>

/* TODO 1: KMP-ийн DFA хүснэгтийг байгуул.
 *
 * Хүснэгт нь нэг хэмжээст массив: dfa[c*m+j]. Эхлээд 0 төлөвийн
 * шилжилтүүдийг тогтооно. Дараагийн төлөвүүдэд өмнөх мэдээллийг ашиглана.
 * Бүтэн match-ийн дараах restart төлөвийг мөн буцаах шаардлагатай.
 * Зорилт: O(256*m) хугацаа. Санах ойг дуудагч олгосон байна.
 */
void kmp_build_dfa(const unsigned char *pattern, size_t m, size_t *dfa,
                   size_t *restart)
{
   size_t c, j;
    size_t X = 0;

    for (c = 0; c < KMP_ALPHABET; c++) {
        for (j = 0; j < m; j++) {
            dfa[c * m + j] = 0;
        }
    }

    dfa[(size_t)pattern[0] * m] = 1;

    for (j = 1; j < m; j++) {
        for (c = 0; c < KMP_ALPHABET; c++) {
            dfa[c * m + j] = dfa[c * m + X];
        }

        dfa[(size_t)pattern[j] * m + j] = j + 1;

        X = dfa[(size_t)pattern[j] * m + X];
    }

    *restart = X;
    /* TODO: дээрх эхлүүлэлтийг гүйцээ. */
}

/* TODO 2: DFA ашиглан бүх олдцыг хай.
 *
 * - search.h дахь оролт болон буцаах утгын гэрээг мөрдөнө.
 * - DFA-ийн хэмжээг тооцохдоо size_t overflow-ийг шалгана.
 * - Текстийг зүүнээс баруун тийш нэг удаа уншина.
 * - Бүтэн match бүрт emit(start, context) дуудна; дараа нь restart
 *   төлөвөөс үргэлжлүүлж, давхцсан match-ийг алгасахгүй.
 * - Бүх буцах зам дээр өөрийн олгосон санах ойг чөлөөлнө.
 *
 * Бэлтгэл + хайлт: O(256*m+n), emit-ийн өөрийн ажлыг оруулаагүй.
 * Нэмэлт санах ой: O(256*m).
 * main() аль хэдийн -i сонголтын нормчлолыг хийсэн байна.
 */
int search_all(const unsigned char *text, size_t n,
               const unsigned char *pattern, size_t m,
               match_fn emit, void *context)
{
    size_t *dfa;
    size_t restart;
    size_t state = 0;
    size_t i;
    size_t count;

    if (m == 0 || pattern == NULL || emit == NULL ||
        (n > 0 && text == NULL)) {
        return SEARCH_BAD_ARGUMENT;
    }

    if (n == 0 || m > n) {
        return SEARCH_OK;
    }

    if (m > SIZE_MAX / KMP_ALPHABET) {
        return SEARCH_NO_MEMORY;
    }

    count = KMP_ALPHABET * m;

    if (count > SIZE_MAX / sizeof(size_t)) {
        return SEARCH_NO_MEMORY;
    }

    dfa = malloc(count * sizeof(size_t));

    if (dfa == NULL) {
        return SEARCH_NO_MEMORY;
    }

    kmp_build_dfa(pattern, m, dfa, &restart);

    for (i = 0; i < n; i++) {
        state = dfa[(size_t)text[i] * m + state];

        if (state == m) {
            size_t position = i + 1 - m;

            if (emit(position, context) != 0) {
                free(dfa);
                return SEARCH_OUTPUT_ERROR;
            }

            state = restart;
        }
    }

    free(dfa);

    return SEARCH_OK;
}
