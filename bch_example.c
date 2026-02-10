/**
 * BCH Encoder/Decoder Example Usage
 * 
 * Demonstrates how to use the C BCH API
 */

#include "bch.h"
#include <stdio.h>
#include <inttypes.h>

/* Helper function to print binary */
void print_binary(const char *label, uint64_t value, int bits) {
    printf("%s: ", label);
    for (int i = bits - 1; i >= 0; i--) {
        printf("%d", (int)((value >> i) & 1));
        if (i % 8 == 0 && i != 0) printf(" ");
    }
    printf(" (0x%016" PRIx64 ")\n", value);
}

/* Example 1: Basic Encoding and Decoding */
void example1_basic_encode_decode(void) {
    printf("\n=== Example 1: Basic Encode/Decode ===\n");
    
    /* Original data (56 bits) */
    uint64_t original_data = 0xAAAAAAAAAAAAAA;  /* Alternating bits */
    
    print_binary("Original data ", original_data, 56);
    
    /* Encode */
    uint64_t codeword;
    int result = bch_encode(original_data, &codeword);
    
    if (result == BCH_SUCCESS) {
        printf("✓ Encoding successful\n");
        print_binary("Encoded codeword", codeword, 64);
    } else {
        printf("✗ Encoding failed\n");
        return;
    }
    
    /* Decode */
    uint64_t decoded_data;
    result = bch_decode(codeword, &decoded_data);
    
    if (result == BCH_SUCCESS) {
        printf("✓ Decoding successful\n");
        print_binary("Decoded data  ", decoded_data, 56);
        
        if (decoded_data == original_data) {
            printf("✓ Data matches original!\n");
        } else {
            printf("✗ Data mismatch!\n");
        }
    } else {
        printf("✗ Decoding failed\n");
    }
}

/* Example 2: Error Correction */
void example2_error_correction(void) {
    printf("\n=== Example 2: Single Error Correction ===\n");
    
    uint64_t original_data = 0x123456789ABCDE;
    uint64_t codeword;
    
    /* Encode */
    bch_encode(original_data, &codeword);
    print_binary("Valid codeword", codeword, 64);
    
    /* Inject error at bit 30 */
    uint64_t corrupted = codeword ^ (UINT64_C(1) << 30);
    print_binary("Corrupted (bit 30)", corrupted, 64);
    
    /* Try to decode corrupted codeword */
    uint64_t decoded_data;
    int result = bch_decode(corrupted, &decoded_data);
    
    if (result == BCH_SUCCESS) {
        printf("✓ Error corrected successfully!\n");
        print_binary("Decoded data", decoded_data, 56);
        
        if (decoded_data == original_data) {
            printf("✓ Matches original data!\n");
        }
    } else {
        printf("✗ Could not correct error\n");
    }
}

/* Example 3: Multiple Errors (Uncorrectable) */
void example3_multiple_errors(void) {
    printf("\n=== Example 3: Multiple Errors (Uncorrectable) ===\n");
    
    uint64_t original_data = 0xFEDCBA98765432;
    uint64_t codeword;
    
    /* Encode */
    bch_encode(original_data, &codeword);
    print_binary("Valid codeword", codeword, 64);
    
    /* Inject 2 errors at bits 20 and 40 */
    uint64_t corrupted = codeword ^ (UINT64_C(1) << 20) ^ (UINT64_C(1) << 40);
    print_binary("Corrupted (2 errors)", corrupted, 64);
    
    /* Try to decode */
    uint64_t decoded_data;
    int result = bch_decode(corrupted, &decoded_data);
    
    if (result == BCH_ERROR_UNCORRECTABLE) {
        printf("✓ Correctly detected uncorrectable errors\n");
    } else if (result == BCH_SUCCESS) {
        printf("✗ Unexpected: decoder should fail with 2 errors\n");
    }
}

/* Example 4: Validation Check */
void example4_validation(void) {
    printf("\n=== Example 4: Codeword Validation ===\n");
    
    uint64_t data = 0x555555555555;
    uint64_t codeword;
    
    bch_encode(data, &codeword);
    
    /* Check valid codeword */
    if (bch_is_valid(codeword)) {
        printf("✓ Valid codeword detected\n");
    } else {
        printf("✗ Valid codeword marked as invalid\n");
    }
    
    /* Check corrupted codeword */
    uint64_t corrupted = codeword ^ (UINT64_C(1) << 15);
    if (!bch_is_valid(corrupted)) {
        printf("✓ Invalid codeword detected\n");
    } else {
        printf("✗ Invalid codeword marked as valid\n");
    }
}

/* Example 5: Syndrome Analysis */
void example5_syndrome_analysis(void) {
    printf("\n=== Example 5: Syndrome Analysis ===\n");
    
    uint64_t data = 0x0F0F0F0F0F0F0F;
    uint64_t codeword;
    
    bch_encode(data, &codeword);
    
    /* Calculate syndromes for valid codeword */
    uint8_t s1, s2;
    bch_calculate_syndromes(codeword, &s1, &s2);
    printf("Valid codeword syndromes: S1=0x%02X, S2=0x%02X\n", s1, s2);
    
    /* Calculate syndromes for corrupted codeword */
    uint64_t corrupted = codeword ^ (UINT64_C(1) << 25);
    bch_calculate_syndromes(corrupted, &s1, &s2);
    printf("Corrupted codeword syndromes: S1=0x%02X, S2=0x%02X\n", s1, s2);
    
    if (s1 != 0) {
        printf("✓ Error detected via syndrome\n");
    }
}

/* Example 6: Batch Processing */
void example6_batch_processing(void) {
    printf("\n=== Example 6: Batch Processing ===\n");
    
    uint64_t test_data[] = {
        0x000000000000,
        0xFFFFFFFFFFFF,
        0xAAAAAAAAAAAA,
        0x123456789ABC,
        0xDEADBEEFCAFE
    };
    
    int num_tests = sizeof(test_data) / sizeof(test_data[0]);
    int success_count = 0;
    
    for (int i = 0; i < num_tests; i++) {
        uint64_t codeword, decoded;
        
        if (bch_encode(test_data[i], &codeword) == BCH_SUCCESS &&
            bch_decode(codeword, &decoded) == BCH_SUCCESS &&
            decoded == test_data[i]) {
            success_count++;
        }
    }
    
    printf("Processed %d test cases\n", num_tests);
    printf("Success: %d/%d\n", success_count, num_tests);
}

int main(void) {
    printf("BCH (63,56) Encoder/Decoder - C API Examples\n");
    printf("=============================================\n");
    
    example1_basic_encode_decode();
    example2_error_correction();
    example3_multiple_errors();
    example4_validation();
    example5_syndrome_analysis();
    example6_batch_processing();
    
    printf("\n=== All examples completed ===\n");
    
    return 0;
}
