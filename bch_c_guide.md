# BCH (63,56) C Implementation Guide

## 1. Introduction
This library provides a high-performance, embedded-friendly C implementation of the **BCH (63,56)** error-correcting code. It follows the **CCSDS 231.0-B-4** standard and is designed for critical communication systems requiring reliability and low overhead.

### Key Features
- **Standard Compliant**: Implements CCSDS 231.0-B-4 BCH code.
- **Single Error Correction**: Detects and corrects any single-bit error in a 64-bit codeword.
- **Double Error Detection**: Deterministically detects double-bit errors.
- **Zero-Allocation**: Uses only stack memory; no `malloc`/`free`.
- **Endian-Neutral**: Works on both big-endian and little-endian architectures.

---

## 2. Technical Specifications

### Code Parameters
| Parameter | Value | Description |
|-----------|-------|-------------|
| **(n, k)** | (63, 56) | 63-bit codeword carrying 56 bits of information |
| **Block Size** | 64 bits | Implementation uses 64-bit word (63 bits + 1 filler) |
| **Parity Bits** | 7 | Error control bits appended to data |
| **Filler Bit** | 1 | LSB is always 0 (filler) |
| **Hamming Distance** | 3 | Allows correction of 1 error or detection of 2 errors |

### Generator Polynomial
The code uses the generator polynomial $g(x) = x^7 + x^6 + x^2 + 1$.
- **Binary**: `0b011000101`
- **Hex**: `0xC5`

### Codeword Structure
The 64-bit codeword is structured as follows (MSB to LSB):

```
Bits:   [63 ... 8]  [7 ... 1]   [0]
Content: [Data (56)] [Parity (7)] [Filler(0)]
```
- **Data**: 56 bits of information.
- **Parity**: 7 bits calculated such that the polynomial $C(x)$ is divisible by $g(x)$.
- **Filler**: 1 bit (LSB) set to 0.

---

## 3. Algorithm Details

### Encoding Process
1. Input 56-bit data is aligned to the upper bits of a 64-bit word.
2. The data is treated as a polynomial $D(x)$ multiplied by $x^7$ (left shift by 7).
3. Parity bits $R(x)$ are calculated as $R(x) = (D(x) \cdot x^7) \pmod{g(x)}$ using **GF(2)** polynomial arithmetic.
4. The final codeword is constructed as $(D(x) \cdot x^8) + (R(x) \cdot x^1)$. The LSB is the filler bit (0).

### Decoding Process
1. **Syndrome Calculation**: The received codeword is divided by $g(x)$. The remainder is the syndrome.
   - If `Syndrome == 0`: Codeword is valid (or contains undetectable errors).
   - If `Syndrome != 0`: Errors detected.
2. **Error Correction**: 
   - A look-up table maps syndromes to error positions.
   - If the syndrome matches a known single-bit error pattern, the bit is flipped to correct it.
   - If the syndrome is non-zero but not in the table, it indicates uncorrectable errors (2 or more).

---

## 4. C API Reference

### `bch_encode`
Encodes 56-bit data into a 64-bit codeword.

```c
int bch_encode(uint64_t data, uint64_t *codeword);
```
- **data**: Input data (lower 56 bits used).
- **codeword**: Output pointer for the 64-bit codeword.
- **Returns**: `BCH_SUCCESS` (0) or error code.

### `bch_decode`
Decodes a codeword, correcting single-bit errors.

```c
int bch_decode(uint64_t codeword, uint64_t *data);
```
- **codeword**: The 64-bit received word.
- **data**: Output pointer for the decoded 56-bit data.
- **Returns**: 
  - `BCH_SUCCESS`: Success (0 or 1 error corrected).
  - `BCH_ERROR_UNCORRECTABLE`: >1 errors detected.

### `bch_is_valid`
Fast validation check.

```c
bool bch_is_valid(uint64_t codeword);
```
- **Returns**: `true` if codeword has syndrome 0, `false` otherwise.

---

## 5. Integration Guide

### Option A: Direct Source Integration
Copy the following files to your source tree:
- `bch.h`
- `bch.c`

Compile `bch.c` along with your sources:
```bash
gcc -c bch.c -O2 -std=c99
gcc main.c bch.o -o my_app
```

### Option B: Static Library
Build the static library using the provided Makefile:
```bash
make libbch.a
```
Link against it:
```bash
gcc main.c -L. -lbch -o my_app
```

---

## 6. Performance

### Memory Footprint
- **Code Size**: ~1KB (depending on optimization)
- **Stack Usage**: Very low (< 64 bytes)
- **Static Data**: 128 bytes (Lookup tables)

### Timing
- **Encode**: ~100-200 cycles (using optimized GF(2) division).
- **Decode**: ~150-250 cycles.

---

## 7. Troubleshooting

### Common Issues
1. **Decoder always returns Error**:
   - Ensure the definition of `BCH_GENERATOR_POLY` is `0xC5`. Legacy/Incorrect definitions (e.g., `0x85`) will break compatibility.
   - Ensure input data is valid.

2. **Decoded Data Mismatch**:
   - The API returns 56-bit data right-aligned in a 64-bit integer.
   - Ensure you are masking the input data to 56 bits before comparison if your source data contains garbage in the upper 8 bits.

3. **Linker Errors**:
   - Ensure `bch.c` is compiled and linked.
   - If using C++, ensure `extern "C"` guards are present in `bch.h` (input file handles this).

---

## 8. Development & Testing

### Running Tests
The project includes a comprehensive test suite covering enc/dec roundtrips, error injection, and edge cases.

```bash
make test
```

### Verification Script
For full validation against random vectors:
```bash
./verify_all.sh
```

---

## 9. References
- **CCSDS 231.0-B-4**: *TC Synchronization and Channel Coding*
- **Reference Implementation**: `comms-physical-layer` (C++)
