/**
 * BCH (63,56) Encoder/Decoder - C API
 * 
 * Based on CCSDS 231.0-B-4 standard
 * Generator polynomial: g(x) = x^7 + x^6 + x^2 + 1
 * 
 * This implementation provides:
 * - Encoding: 56-bit data -> 64-bit codeword
 * - Decoding: 64-bit codeword -> 56-bit data (with error correction)
 */

#ifndef BCH_H
#define BCH_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* BCH Code Parameters */
#define BCH_N 63                    /* Codeword length */
#define BCH_K 56                    /* Information bits */
#define BCH_PARITY_BITS 7           /* Parity bits */
#define BCH_FILLER_BIT 1            /* Filler bit */
#define BCH_ERROR_CONTROL_BITS 8    /* Parity + Filler */

/* Generator polynomial: x^7 + x^6 + x^2 + 1 */
#define BCH_GENERATOR_POLY 0xC5     /* 0b011000101 */

/* Return codes */
#define BCH_SUCCESS 0
#define BCH_ERROR_UNCORRECTABLE -1
#define BCH_ERROR_INVALID_INPUT -2

/**
 * BCH Encoder
 * 
 * Encodes 56-bit information into a 64-bit BCH codeword.
 * 
 * @param data      56-bit input data (only lower 56 bits used)
 * @param codeword  Pointer to store the 64-bit encoded codeword
 * @return          BCH_SUCCESS on success, error code otherwise
 */
int bch_encode(uint64_t data, uint64_t *codeword);

/**
 * BCH Decoder
 * 
 * Decodes a 64-bit BCH codeword and corrects up to 1 bit error.
 * 
 * @param codeword  64-bit received codeword
 * @param data      Pointer to store the decoded 56-bit data
 * @return          BCH_SUCCESS if decoded successfully,
 *                  BCH_ERROR_UNCORRECTABLE if too many errors detected
 */
int bch_decode(uint64_t codeword, uint64_t *data);

/**
 * Calculate syndromes for error detection
 * 
 * @param codeword  64-bit codeword to analyze
 * @param s1        Pointer to store syndrome 1
 * @param s2        Pointer to store syndrome 2
 */
void bch_calculate_syndromes(uint64_t codeword, uint8_t *s1, uint8_t *s2);

/**
 * Check if a codeword is valid (no errors detected)
 * 
 * @param codeword  64-bit codeword to check
 * @return          true if valid, false if errors detected
 */
bool bch_is_valid(uint64_t codeword);

#ifdef __cplusplus
}
#endif

#endif /* BCH_H */
