/**
 * BCH (63,56) Encoder/Decoder - C Implementation
 * 
 * Converted from C++ implementation in comms-physical-layer
 */

#include "bch.h"
#include <string.h>

/* Primitive elements lookup table for GF(2^6) */
static const uint8_t primitive_elements[64] = {
    1,   2,   4,   8,   16,  32,  64,  69,
    79,  91,  115, 35,  70,  73,  87,  107,
    19,  38,  76,  93,  127, 59,  118, 41,
    82,  97,  7,   14,  28,  56,  112, 37,
    74,  81,  103, 11,  22,  44,  88,  117,
    47,  94,  121, 55,  110, 25,  50,  100,
    13,  26,  52,  104, 21,  42,  84,  109,
    31,  62,  124, 61,  122, 49,  98,  1
};

/* Syndrome to error position lookup table */
typedef struct {
    uint8_t syndrome;
    uint8_t position;
} syndrome_entry_t;

static const syndrome_entry_t syndrome_table[] = {
    {98, 0},   {49, 1},   {122, 2},  {61, 3},   {124, 4},  {62, 5},
    {31, 6},   {109, 7},  {84, 8},   {42, 9},   {21, 10},  {104, 11},
    {52, 12},  {26, 13},  {13, 14},  {100, 15}, {50, 16},  {25, 17},
    {110, 18}, {55, 19},  {121, 20}, {94, 21},  {47, 22},  {117, 23},
    {88, 24},  {44, 25},  {22, 26},  {11, 27},  {103, 28}, {81, 29},
    {74, 30},  {37, 31},  {112, 32}, {56, 33},  {28, 34},  {14, 35},
    {7, 36},   {97, 37},  {82, 38},  {41, 39},  {118, 40}, {59, 41},
    {127, 42}, {93, 43},  {76, 44},  {38, 45},  {19, 46},  {107, 47},
    {87, 48},  {73, 49},  {70, 50},  {35, 51},  {115, 52}, {91, 53},
    {79, 54},  {69, 55},  {64, 56},  {32, 57},  {16, 58},  {8, 59},
    {4, 60},   {2, 61},   {1, 62}
};

#define SYNDROME_TABLE_SIZE (sizeof(syndrome_table) / sizeof(syndrome_entry_t))

/* Helper function: Count leading zeros (bit width calculation) */
static inline uint8_t bit_width(uint64_t value) {
    if (value == 0) return 0;
    uint8_t width = 0;
    while (value) {
        width++;
        value >>= 1;
    }
    return width;
}

/* Helper function: Binary polynomial modulo in GF(2) */
static uint64_t polynomial_mod(uint64_t dividend, uint64_t divisor) {
    if (divisor == 0 || dividend == 0) {
        return 0;
    }
    
    int dividend_degree = bit_width(dividend) - 1;
    int divisor_degree = bit_width(divisor) - 1;
    
    /* Perform polynomial long division in GF(2) */
    while (dividend_degree >= divisor_degree) {
        /* Align divisor with highest bit of dividend and XOR */
        dividend ^= (divisor << (dividend_degree - divisor_degree));
        
        /* Recalculate degree after XOR */
        dividend_degree = bit_width(dividend) - 1;
    }
    
    /* Return remainder */
    return dividend;
}

/* Helper function: Lookup error position from syndrome */
static int lookup_error_position(uint8_t syndrome, uint8_t *position) {
    for (size_t i = 0; i < SYNDROME_TABLE_SIZE; i++) {
        if (syndrome_table[i].syndrome == syndrome) {
            *position = syndrome_table[i].position;
            return 1;  /* Found */
        }
    }
    return 0;  /* Not found */
}

/* Calculate syndromes */
void bch_calculate_syndromes(uint64_t codeword, uint8_t *s1, uint8_t *s2) {
    uint64_t syndrome1 = 0, syndrome2 = 0;
    size_t index = 0;
    uint64_t temp_codeword = codeword;
    
    while (temp_codeword) {
        uint8_t current_bit = temp_codeword & 1;
        if (current_bit == 1) {
            syndrome1 ^= primitive_elements[index % 63];
            syndrome2 ^= primitive_elements[(2 * index) % 63];
        }
        index++;
        temp_codeword >>= 1;
    }
    
    /* Calculate remainder by generator polynomial */
    *s1 = (uint8_t)polynomial_mod(syndrome1, BCH_GENERATOR_POLY);
    *s2 = (uint8_t)polynomial_mod(syndrome2, BCH_GENERATOR_POLY);
}

/* Check if codeword is valid */
bool bch_is_valid(uint64_t codeword) {
    uint8_t s1, s2;
    bch_calculate_syndromes(codeword, &s1, &s2);
    return (s1 == 0);
}

/* BCH Encoder */
int bch_encode(uint64_t data, uint64_t *codeword) {
    if (codeword == NULL) {
        return BCH_ERROR_INVALID_INPUT;
    }
    
    /* Ensure only 56 bits of data are used */
    data &= 0x00FFFFFFFFFFFFFF;  /* Mask to 56 bits */
    
    /* Shift data left by 8 bits to make room for parity + filler */
    uint64_t shifted_data = data << BCH_ERROR_CONTROL_BITS;
    
    /* Calculate parity bits using polynomial modulo */
    /* Calculate parity for (data << 7) to ensure x(Data*x^7 + Parity) = 0 mod g(x) */
    uint64_t remainder = polynomial_mod(data << BCH_PARITY_BITS, BCH_GENERATOR_POLY);
    
    /* Combine: data (shifted) + parity bits + filler bit (0) */
    /* Parity bits in positions 7-1, filler bit at position 0 */
    *codeword = shifted_data | (remainder << 1);
    
    return BCH_SUCCESS;
}

/* BCH Decoder */
int bch_decode(uint64_t codeword, uint64_t *data) {
    if (data == NULL) {
        return BCH_ERROR_INVALID_INPUT;
    }
    
    uint8_t syndrome1, syndrome2;
    bch_calculate_syndromes(codeword, &syndrome1, &syndrome2);
    
    if (syndrome1 == 0) {
        /* No errors detected - extract information bits */
        *data = codeword >> BCH_ERROR_CONTROL_BITS;
        return BCH_SUCCESS;
    }
    
    /* Check if single error can be corrected */
    uint8_t error_position;
    if (lookup_error_position(syndrome1, &error_position)) {
        /* Single error detected - correct it */
        uint64_t bit_position = 63 - error_position - 1;
        codeword ^= (UINT64_C(1) << bit_position);
        
        /* Extract corrected information bits */
        *data = codeword >> BCH_ERROR_CONTROL_BITS;
        return BCH_SUCCESS;
    }
    
    /* Multiple errors - cannot correct */
    return BCH_ERROR_UNCORRECTABLE;
}
