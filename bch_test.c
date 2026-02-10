/**
 * BCH Encoder/Decoder Test Program
 * 
 * Tests matching the original C++ test cases
 */

#include "bch.h"
#include <stdio.h>
#include <inttypes.h>
#include <stdbool.h>

#define TEST_PASS "\033[32m✓ PASS\033[0m"
#define TEST_FAIL "\033[31m✗ FAIL\033[0m"

static int tests_passed = 0;
static int tests_failed = 0;

void test_assert(bool condition, const char *test_name) {
    if (condition) {
        printf("%s: %s\n", TEST_PASS, test_name);
        tests_passed++;
    } else {
        printf("%s: %s\n", TEST_FAIL, test_name);
        tests_failed++;
    }
}

/* Test 1: Decode word with 1 error - should succeed */
void test_decode_single_error_1(void) {
    printf("\n--- Test 1: Decode word with 1 error (case 1) ---\n");
    
    uint64_t corrupted = 0b1110101010101010101010101010101010101010101010101010101001010000ULL;
    uint64_t expected = 0b10101010101010101010101010101010101010101010101010101010ULL;
    uint64_t decoded;
    
    int result = bch_decode(corrupted, &decoded);
    
    test_assert(result == BCH_SUCCESS, "Decoding should succeed");
    test_assert(decoded == expected, "Decoded value should match expected");
}

/* Test 2: Decode another word with 1 error - should succeed */
void test_decode_single_error_2(void) {
    printf("\n--- Test 2: Decode word with 1 error (case 2) ---\n");
    
    uint64_t corrupted = 0b1011101010101010101010101010101010101010101010101010101001010000ULL;
    uint64_t expected = 0b10101010101010101010101010101010101010101010101010101010ULL;
    uint64_t decoded;
    
    int result = bch_decode(corrupted, &decoded);
    
    test_assert(result == BCH_SUCCESS, "Decoding should succeed");
    test_assert(decoded == expected, "Decoded value should match expected");
}

/* Test 3: Decode word with no errors - should succeed */
void test_decode_no_errors(void) {
    printf("\n--- Test 3: Decode word with no errors ---\n");
    
    uint64_t valid = 0b1010101010101010101010101010101010101010101010101010101001010000ULL;
    uint64_t expected = 0b10101010101010101010101010101010101010101010101010101010ULL;
    uint64_t decoded;
    
    int result = bch_decode(valid, &decoded);
    
    test_assert(result == BCH_SUCCESS, "Decoding should succeed");
    test_assert(decoded == expected, "Decoded value should match expected");
}

/* Test 4: Decode word with 2 errors - should fail */
void test_decode_multiple_errors(void) {
    printf("\n--- Test 4: Decode word with 2 errors ---\n");
    
    uint64_t corrupted = 0b1111101010101010101010101010101010101010101010101010101001010000ULL;
    uint64_t decoded;
    
    int result = bch_decode(corrupted, &decoded);
    
    test_assert(result == BCH_ERROR_UNCORRECTABLE, "Decoding should fail with uncorrectable error");
}

/* Test 5: Encode then decode */
void test_encode_decode_roundtrip(void) {
    printf("\n--- Test 5: Encode/Decode roundtrip ---\n");
    
    uint64_t original_data = 0x123456789ABCDEULL;
    uint64_t codeword, decoded;
    
    int enc_result = bch_encode(original_data, &codeword);
    test_assert(enc_result == BCH_SUCCESS, "Encoding should succeed");
    
    int dec_result = bch_decode(codeword, &decoded);
    test_assert(dec_result == BCH_SUCCESS, "Decoding should succeed");
    test_assert(decoded == original_data, "Decoded data should match original");
}

/* Test 6: Error correction at various positions */
void test_error_correction_positions(void) {
    printf("\n--- Test 6: Error correction at various bit positions ---\n");
    
    uint64_t original_data = 0xAAAAAAAAAAAAAULL;
    uint64_t codeword;
    bch_encode(original_data, &codeword);
    
    /* Test error correction at different positions */
    int positions[] = {0, 10, 20, 30, 40, 50, 60};
    int num_positions = sizeof(positions) / sizeof(positions[0]);
    int corrections = 0;
    
    for (int i = 0; i < num_positions; i++) {
        uint64_t corrupted = codeword ^ (UINT64_C(1) << positions[i]);
        uint64_t decoded;
        
        if (bch_decode(corrupted, &decoded) == BCH_SUCCESS && 
            decoded == original_data) {
            corrections++;
        }
    }
    
    printf("Corrected errors at %d/%d positions\n", corrections, num_positions);
    test_assert(corrections == num_positions, "All single-bit errors should be corrected");
}

/* Test 7: Validation function */
void test_validation(void) {
    printf("\n--- Test 7: Codeword validation ---\n");
    
    uint64_t data = 0x555555555555ULL;
    uint64_t codeword;
    bch_encode(data, &codeword);
    
    test_assert(bch_is_valid(codeword), "Valid codeword should pass validation");
    
    uint64_t corrupted = codeword ^ (UINT64_C(1) << 25);
    test_assert(!bch_is_valid(corrupted), "Corrupted codeword should fail validation");
}

/* Test 8: Syndrome calculation */
void test_syndrome_calculation(void) {
    printf("\n--- Test 8: Syndrome calculation ---\n");
    
    uint64_t data = 0x0F0F0F0F0F0F0FULL;
    uint64_t codeword;
    bch_encode(data, &codeword);
    
    uint8_t s1, s2;
    bch_calculate_syndromes(codeword, &s1, &s2);
    
    test_assert(s1 == 0, "Valid codeword should have syndrome 0");
    
    uint64_t corrupted = codeword ^ (UINT64_C(1) << 15);
    bch_calculate_syndromes(corrupted, &s1, &s2);
    
    test_assert(s1 != 0, "Corrupted codeword should have non-zero syndrome");
}

/* Test 9: Edge cases */
void test_edge_cases(void) {
    printf("\n--- Test 9: Edge cases ---\n");
    
    uint64_t codeword, decoded;
    
    /* All zeros */
    bch_encode(0, &codeword);
    bch_decode(codeword, &decoded);
    test_assert(decoded == 0, "All zeros should encode/decode correctly");
    
    /* All ones (56 bits) */
    uint64_t all_ones = 0xFFFFFFFFFFFFFFULL;
    bch_encode(all_ones, &codeword);
    bch_decode(codeword, &decoded);
    test_assert(decoded == all_ones, "All ones should encode/decode correctly");
}

/* Test 10: NULL pointer handling */
void test_null_pointers(void) {
    printf("\n--- Test 10: NULL pointer handling ---\n");
    
    uint64_t data = 0x123456ULL;
    
    test_assert(bch_encode(data, NULL) == BCH_ERROR_INVALID_INPUT, 
                "Encode with NULL output should return error");
    
    test_assert(bch_decode(data, NULL) == BCH_ERROR_INVALID_INPUT,
                "Decode with NULL output should return error");
}

int main(void) {
    printf("========================================\n");
    printf("BCH (63,56) Encoder/Decoder Test Suite\n");
    printf("========================================\n");
    
    /* Run all tests */
    test_decode_single_error_1();
    test_decode_single_error_2();
    test_decode_no_errors();
    test_decode_multiple_errors();
    test_encode_decode_roundtrip();
    test_error_correction_positions();
    test_validation();
    test_syndrome_calculation();
    test_edge_cases();
    test_null_pointers();
    
    /* Print summary */
    printf("\n========================================\n");
    printf("Test Summary\n");
    printf("========================================\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    printf("Total:  %d\n", tests_passed + tests_failed);
    
    if (tests_failed == 0) {
        printf("\n\033[32m✓ All tests passed!\033[0m\n");
        return 0;
    } else {
        printf("\n\033[31m✗ Some tests failed!\033[0m\n");
        return 1;
    }
}
