# Expected Changes After S-Box Correction

**Date:** 2026-01-31
**Task:** Task 2 of S-Box Data Correction Plan
**Purpose:** Document expected behavior after replacing S-box data

---

## Background

The current implementation contains **incorrect S-box data** extracted from the ZUC-128 specification (RFC 8793, Annex B). According to the analysis in `findings.md`, we need to replace this with the **correct S-box data from the ZUC-256 specification** (Section 6.2.3).

### Current State
- **S-box source:** ZUC-128 specification (RFC 8793, Annex B)
- **Test results:** All 39 tests PASSING (baseline with incorrect data)
- **Test output:** `before-sbox-fix.txt`

---

## What WILL Change After S-Box Replacement

### 1. F Function Outputs
The `f_function()` in `src/zuc256_core.c` uses S-boxes S0 and S1:
```c
static inline uint32_t f_function(uint32_t X, uint32_t Y)
{
    // S-box lookups will produce different values
    uint32_t U = S0[H3(X)] ^ S1[H1(X)];   // These values will change
    uint32_t T = S0[H2(X)] ^ S1[H4(X)];   // These values will change
    // ... rest of function
}
```

**Impact:**
- S0[L] and S1[L] lookup results will be different
- All intermediate values (U, T, F) will change
- Final F function output will be different for same inputs

### 2. Keystream Generation
The keystream depends on F function outputs during both:
- **Initialization phase (49 rounds):** F function updates FSM state (R1, R2)
- **Keystream generation phase:** F function outputs become part of keystream

**Impact:**
- Initialization will produce different internal states
- Keystream words (Z) will be completely different
- All cryptographic outputs will change

### 3. Test Assertions
All tests in `tests/test_init_keystream.c` verify specific values:

**Will FAIL:**
- `test_init_with_values()` - checks specific R1=0x53DCC548, R2=0xC882F173
- `test_lfsr_state_verification()` - checks 16 specific LFSR register values
- `test_basic_keystream_generation()` - checks keystream: 0BD7655F BAAD05BD...
- `test_large_keystream_generation()` - checks first/last words
- `test_keystream_uniqueness()` - checks specific block values
- `test_different_keys_different_keystreams()` - checks specific keystreams
- `test_different_ivs_different_keystreams()` - checks specific keystreams
- `test_clear_state_reinitialize()` - checks reproducibility with specific values

**Expected Result:** All 39 tests will FAIL after S-box replacement

### 4. Intermediate Values
All intermediate cryptographic values will change:
- FSM R1, R2 registers after initialization
- LFSR state after 49 rounds (even though LFSR logic itself doesn't change)
- F function outputs in each round
- Keystream words Z[0], Z[1], etc.

---

## What Will NOT Change

### 1. LFSR Logic
- **Initialization:** `lfsr_init_base()`, `lfsr_load_iv()` - unchanged
- **Mode shift:** `lfsr_mode_shift_work()` - unchanged
- **Update rule:** s[i] = s[i+1] for i<15, s[15] from feedback - unchanged
- **31-bit constraint:** s[i] & 0x7FFFFFFF - unchanged

### 2. Bit Reorganization
- **Logic:** `bit_reorganization()` extracts bits from LFSR
- **Outputs:** X0-X3, Y0-Y3 derived from same bit positions
- **No S-box involvement** - purely bit manipulation

### 3. FSM Structure
- **R1, R2 registers:** Same 32-bit state variables
- **Update logic:** R1 = F(X, Y), R2 = same formula structure
- **Only S-box lookups change** within F function

### 4. Algorithm Structure
- **49-round initialization** - unchanged
- **Keystream generation loop** - unchanged
- **API functions** - unchanged
- **Error handling** - unchanged

### 5. Test Framework
- **Test structure** - unchanged
- **Assertion macros** - unchanged
- **Test count** - still 39 tests

---

## Why Test Failures Are EXPECTED and CORRECT

### Cryptographic Correctness
The S-box is a **cryptographic primitive** that provides non-linearity. Changing S-box data:
1. **Changes all cryptographic outputs** - this is the intended behavior
2. **Does not indicate bugs** - different S-box = different outputs
3. **Is mathematically correct** - each S-box defines a different cipher

### Current Test Values
The current test assertions (R1=0x53DCC548, keystream=0BD7655F...) were generated using the **incorrect ZUC-128 S-box**. These values are:
- **Cryptographically incorrect** for ZUC-256
- **Based on wrong specification**
- **Must change** when we use correct S-box

### Expected Post-Correction Behavior
After S-box replacement:
1. **All 39 tests should FAIL** - this is CORRECT
2. **We need new test vectors** - from ZUC-256 specification test cases
3. **We'll update test assertions** - to match correct expected values

---

## Next Steps (After This Task)

### Task 3: Replace S-Box Data
1. Extract correct S-box data from ZUC-256 spec (Section 6.2.3)
2. Update `src/zuc256_common.h` with S0[256] and S1[256] arrays
3. Compile and verify no syntax errors

### Task 4: Verify Test Failures
1. Run tests: all should FAIL (as documented)
2. Compare output with `before-sbox-fix.txt`
3. Confirm outputs changed as expected

### Task 5: Update Test Vectors
1. Find official ZUC-256 test vectors
2. Update test assertions in `test_init_keystream.c`
3. Verify all tests PASS with correct S-box

---

## References

- **Findings document:** `/home/ray/source/zuc256/findings.md`
- **Current baseline:** `/home/ray/source/zuc256/tests/results/before-sbox-fix.txt`
- **Source code:** `/home/ray/source/zuc256/src/zuc256_core.c`
- **Test file:** `/home/ray/source/zuc256/tests/test_init_keystream.c`

---

## Summary

**Pre-replacement state:** 39/39 tests PASS (with incorrect S-box from ZUC-128)
**Post-replacement state:** 0/39 tests PASS (with correct S-box from ZUC-256)
**This is the EXPECTED and CORRECT behavior.**

The test failures are not bugs - they confirm that:
1. S-box data has been successfully changed
2. Cryptographic outputs have changed as expected
3. We need to update test vectors to match ZUC-256 specification
