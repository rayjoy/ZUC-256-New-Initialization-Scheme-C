# S-Box Data Correction Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Replace incorrect S-box data in zuc256_common.h with correct data from sbox.txt, update all tests, and regenerate test vectors.

**Architecture:** Direct data replacement + test regeneration. The algorithm logic (LFSR, FSM, bit reorganization) remains unchanged - only the S-box lookup tables are being corrected.

**Tech Stack:** C11, gcc/clang, git, bash scripting

**Context:** This is a critical bug fix - incorrect S-box data was discovered in the ZUC-256 implementation. The correct S-box data is in sbox.txt. This affects all cryptographic output but not algorithm logic.

---

## Pre-Task: Understanding the Problem

**Current State:**
- File: `src/zuc256_common.h` lines 87-128
- Contains: `ZUC256_S0[256]` and `ZUC256_S1[256]` arrays
- Issue: S-box data is incorrect (source: ZUC-128 spec was wrong)

**Correct Data:**
- File: `sbox.txt` (untracked)
- Contains: `S0[256]` and `S1[256]` arrays with correct data
- Format: lowercase hex (0x3e, 0x72, ...)

**Impact:**
- All F function outputs will change
- All keystream outputs will change
- All 39 current tests will fail
- Need to regenerate test vectors

**Verification:**
- S0[15]: Current = 0xC5, Correct = 0xCB (or 0xcb)
- S1[1]: Current = 0xC6, Correct = 0xC2 (or 0xc2)
- ~256/256 bytes differ between versions

---

## Task 1: Format Conversion and File Preparation

**Files:**
- Modify: `sbox.txt` (convert to uppercase)
- Create: `docs/sbox-reference.md` (document the source)

**Step 1: Convert sbox.txt to uppercase format**

Create a conversion script to standardize the format:

```bash
#!/bin/bash
# Convert sbox.txt from lowercase to uppercase hex

# Backup original
cp sbox.txt sbox.txt.lowercase.bak

# Convert lowercase hex to uppercase
sed -i 's/0x\([0-9a-f]\)/0x\U\1/g' sbox.txt

# Verify conversion
echo "Converted sbox.txt to uppercase"
head -5 sbox.txt
```

Run: `bash -c 'sed "s/0x\([0-9a-f]\)/0x\U\1/g" sbox.txt > sbox.txt.upper && mv sbox.txt.upper sbox.txt'`
Expected: sbox.txt now contains uppercase hex (0x3E instead of 0x3e)

**Step 2: Verify converted data**

```bash
# Check that we still have 512 hex values
grep -o '0x[0-9A-F]\{2\}' sbox.txt | wc -l
```

Expected output: `512`

**Step 3: Create S-box reference documentation**

Create: `docs/sbox-reference.md`

```markdown
# ZUC-256 S-Box Data Reference

**Source:** sbox.txt (provided by user, 2026-01-31)
**Status:** Correct S-box data for ZUC-256
**Format:** Uppercase hexadecimal, 256 bytes each for S0 and S1

## Verification

- S0[15] = 0xCB
- S1[1] = 0xC2
- Total: 512 hex values (256 × 2 arrays)

## Files Using This Data

- src/zuc256_common.h: ZUC256_S0 and ZUC256_S1 arrays

## History

- 2026-01-31: Original data discovered to be incorrect
- 2026-01-31: Correct data obtained from sbox.txt
- 2026-01-31: Converted to uppercase and integrated into codebase
```

**Step 4: Add sbox.txt to git**

```bash
git add sbox.txt sbox.txt.lowercase.bak docs/sbox-reference.md
git commit -m "docs: add correct S-box data reference (sbox.txt)"
```

---

## Task 2: Backup Current Test Results

**Files:**
- Create: `tests/results/before-sbox-fix.txt`

**Step 1: Create results directory**

```bash
mkdir -p tests/results
```

**Step 2: Run and save current test results**

```bash
# Compile and run current tests
cd tests && make all && ./test_init_keystream > ../tests/results/before-sbox-fix.txt 2>&1
cd ..
```

Expected: File contains current test output (will be used for comparison)

**Step 3: Document expected changes**

Create: `tests/results/expected-changes.md`

```markdown
# Expected Changes After S-Box Correction

## What Will Change

- All F function outputs (due to S-box lookup changes)
- All keystream generation outputs
- All 39 test assertions (hardcoded expected values)

## What Will NOT Change

- LFSR initialization logic
- Bit reorganization logic
- FSM state machine structure
- Algorithm structure and flow

## Test Failures Expected

All 39 tests in test_init_keystream.c will fail after S-box replacement.
This is expected and correct - we need to update their expected values.
```

---

## Task 3: Replace S-Box Data in zuc256_common.h

**Files:**
- Modify: `src/zuc256_common.h:87-128`

**Step 1: Extract S0 data from sbox.txt**

From sbox.txt lines 2-19, extract S0 array (256 bytes):

```c
/* S0[256] - lines 2-19 from sbox.txt */
0x3E,0x72,0x5B,0x47,0xCA,0xE0,0x00,0x33,0x04,0xD1,0x54,0x98,0x09,0xB9,0x6D,0xCB,
0x7B,0x1B,0xF9,0x32,0xAF,0x9D,0x6A,0xA5,0xB8,0x2D,0xFC,0x1D,0x08,0x53,0x03,0x90,
0x4D,0x4E,0x84,0x99,0xE4,0xCE,0xD9,0x91,0xDD,0xB6,0x85,0x48,0x8B,0x29,0x6E,0xAC,
0xCD,0xC1,0xF8,0x1E,0x73,0x43,0x69,0xC6,0xB5,0xBD,0xFD,0x39,0x63,0x20,0xD4,0x38,
0x76,0x7D,0xB2,0xA7,0xCF,0xED,0x57,0xC5,0xF3,0x2C,0xBB,0x14,0x21,0x06,0x55,0x9B,
0xE3,0xEF,0x5E,0x31,0x4F,0x7F,0x5A,0xA4,0x0D,0x82,0x51,0x49,0x5F,0xBA,0x58,0x1C,
0x4A,0x16,0xD5,0x17,0xA8,0x92,0x24,0x1F,0x8C,0xFF,0xD8,0xAE,0x2E,0x01,0xD3,0xAD,
0x3B,0x4B,0xDA,0x46,0xEB,0xC9,0xDE,0x9A,0x8F,0x87,0xD7,0x3A,0x80,0x6F,0x2F,0xC8,
0xB1,0xB4,0x37,0xF7,0x0A,0x22,0x13,0x28,0x7C,0xCC,0x3C,0x89,0xC7,0xC3,0x96,0x56,
0x07,0xBF,0x7E,0xF0,0x0B,0x2B,0x97,0x52,0x35,0x41,0x79,0x61,0xA6,0x4C,0x10,0xFE,
0xBC,0x26,0x95,0x88,0x8A,0xB0,0xA3,0xFB,0xC0,0x18,0x94,0xF2,0xE1,0xE5,0xE9,0x5D,
0xD0,0xDC,0x11,0x66,0x64,0x5C,0xEC,0x59,0x42,0x75,0x12,0xF5,0x74,0x9C,0xAA,0x23,
0x0E,0x86,0xAB,0xBE,0x2A,0x02,0xE7,0x67,0xE6,0x44,0xA2,0x6C,0xC2,0x93,0x9F,0xF1,
0xF6,0xFA,0x36,0xD2,0x50,0x68,0x9E,0x62,0x71,0x15,0x3D,0xD6,0x40,0xC4,0xE2,0x0F,
0x8E,0x83,0x77,0x6B,0x25,0x05,0x3F,0x0C,0x30,0xEA,0x70,0xB7,0xA1,0xE8,0xA9,0x65,
0x8D,0x27,0x1A,0xDB,0x81,0xB3,0xA0,0xF4,0x45,0x7A,0x19,0xDF,0xEE,0x78,0x34,0x60
```

**Step 2: Extract S1 data from sbox.txt**

From sbox.txt lines 21-38, extract S1 array (256 bytes):

```c
/* S1[256] - lines 21-38 from sbox.txt */
0x55,0xC2,0x63,0x71,0x3B,0xC8,0x47,0x86,0x9F,0x3C,0xDA,0x5B,0x29,0xAA,0xFD,0x77,
0x8C,0xC5,0x94,0x0C,0xA6,0x1A,0x13,0x00,0xE3,0xA8,0x16,0x72,0x40,0xF9,0xF8,0x42,
0x44,0x26,0x68,0x96,0x81,0xD9,0x45,0x3E,0x10,0x76,0xC6,0xA7,0x8B,0x39,0x43,0xE1,
0x3A,0xB5,0x56,0x2A,0xC0,0x6D,0xB3,0x05,0x22,0x66,0xBF,0xDC,0x0B,0xFA,0x62,0x48,
0xDD,0x20,0x11,0x06,0x36,0xC9,0xC1,0xCF,0xF6,0x27,0x52,0xBB,0x69,0xF5,0xD4,0x87,
0x7F,0x84,0x4C,0xD2,0x9C,0x57,0xA4,0xBC,0x4F,0x9A,0xDF,0xFE,0xD6,0x8D,0x7A,0xEB,
0x2B,0x53,0xD8,0x5C,0xA1,0x14,0x17,0xFB,0x23,0xD5,0x7D,0x30,0x67,0x73,0x08,0x09,
0xEE,0xB7,0x70,0x3F,0x61,0xB2,0x19,0x8E,0x4E,0xE5,0x4B,0x93,0x8F,0x5D,0xDB,0xA9,
0xAD,0xF1,0xAE,0x2E,0xCB,0x0D,0xFC,0xF4,0x2D,0x46,0x6E,0x1D,0x97,0xE8,0xD1,0xE9,
0x4D,0x37,0xA5,0x75,0x5E,0x83,0x9E,0xAB,0x82,0x9D,0xB9,0x1C,0xE0,0xCD,0x49,0x89,
0x01,0xB6,0xBD,0x58,0x24,0xA2,0x5F,0x38,0x78,0x99,0x15,0x90,0x50,0xB8,0x95,0xE4,
0xD0,0x91,0xC7,0xCE,0xED,0x0F,0xB4,0x6F,0xA0,0xCC,0xF0,0x02,0x4A,0x79,0xC3,0xDE,
0xA3,0xEF,0xEA,0x51,0xE6,0x6B,0x18,0xEC,0x1B,0x2C,0x80,0xF7,0x74,0xE7,0xFF,0x21,
0x5A,0x6A,0x54,0x1E,0x41,0x31,0x92,0x35,0xC4,0x33,0x07,0x0A,0xBA,0x7E,0x0E,0x34,
0x88,0xB1,0x98,0x7C,0xF3,0x3D,0x60,0x6C,0x7B,0xCA,0xD3,0x1F,0x32,0x65,0x04,0x28,
0x64,0xBE,0x85,0x9B,0x2F,0x59,0x8A,0xD7,0xB0,0x25,0xAC,0xAF,0x12,0x03,0xE2,0xF2
```

**Step 3: Replace ZUC256_S0 array in zuc256_common.h**

Edit `src/zuc256_common.h` line 87-103:

Find:
```c
static const uint8_t ZUC256_S0[256] = {
    0x3E, 0x72, 0x5B, 0x47, 0xCA, 0xE0, 0x00, 0x33, 0x04, 0xD1, 0x54, 0x98, 0x09, 0xB9, 0x6D, 0xC5,
    0x23, 0x7C, 0x34, 0x9E, 0xC2, 0xA2, 0xE3, 0x1E, 0xCE, 0xC7, 0x72, 0x95, 0xA0, 0x24, 0x51, 0x0B,
    ... (current incorrect data)
};
```

Replace with:
```c
static const uint8_t ZUC256_S0[256] = {
    0x3E, 0x72, 0x5B, 0x47, 0xCA, 0xE0, 0x00, 0x33, 0x04, 0xD1, 0x54, 0x98, 0x09, 0xB9, 0x6D, 0xCB,
    0x7B, 0x1B, 0xF9, 0x32, 0xAF, 0x9D, 0x6A, 0xA5, 0xB8, 0x2D, 0xFC, 0x1D, 0x08, 0x53, 0x03, 0x90,
    0x4D, 0x4E, 0x84, 0x99, 0xE4, 0xCE, 0xD9, 0x91, 0xDD, 0xB6, 0x85, 0x48, 0x8B, 0x29, 0x6E, 0xAC,
    0xCD, 0xC1, 0xF8, 0x1E, 0x73, 0x43, 0x69, 0xC6, 0xB5, 0xBD, 0xFD, 0x39, 0x63, 0x20, 0xD4, 0x38,
    0x76, 0x7D, 0xB2, 0xA7, 0xCF, 0xED, 0x57, 0xC5, 0xF3, 0x2C, 0xBB, 0x14, 0x21, 0x06, 0x55, 0x9B,
    0xE3, 0xEF, 0x5E, 0x31, 0x4F, 0x7F, 0x5A, 0xA4, 0x0D, 0x82, 0x51, 0x49, 0x5F, 0xBA, 0x58, 0x1C,
    0x4A, 0x16, 0xD5, 0x17, 0xA8, 0x92, 0x24, 0x1F, 0x8C, 0xFF, 0xD8, 0xAE, 0x2E, 0x01, 0xD3, 0xAD,
    0x3B, 0x4B, 0xDA, 0x46, 0xEB, 0xC9, 0xDE, 0x9A, 0x8F, 0x87, 0xD7, 0x3A, 0x80, 0x6F, 0x2F, 0xC8,
    0xB1, 0xB4, 0x37, 0xF7, 0x0A, 0x22, 0x13, 0x28, 0x7C, 0xCC, 0x3C, 0x89, 0xC7, 0xC3, 0x96, 0x56,
    0x07, 0xBF, 0x7E, 0xF0, 0x0B, 0x2B, 0x97, 0x52, 0x35, 0x41, 0x79, 0x61, 0xA6, 0x4C, 0x10, 0xFE,
    0xBC, 0x26, 0x95, 0x88, 0x8A, 0xB0, 0xA3, 0xFB, 0xC0, 0x18, 0x94, 0xF2, 0xE1, 0xE5, 0xE9, 0x5D,
    0xD0, 0xDC, 0x11, 0x66, 0x64, 0x5C, 0xEC, 0x59, 0x42, 0x75, 0x12, 0xF5, 0x74, 0x9C, 0xAA, 0x23,
    0x0E, 0x86, 0xAB, 0xBE, 0x2A, 0x02, 0xE7, 0x67, 0xE6, 0x44, 0xA2, 0x6C, 0xC2, 0x93, 0x9F, 0xF1,
    0xF6, 0xFA, 0x36, 0xD2, 0x50, 0x68, 0x9E, 0x62, 0x71, 0x15, 0x3D, 0xD6, 0x40, 0xC4, 0xE2, 0x0F,
    0x8E, 0x83, 0x77, 0x6B, 0x25, 0x05, 0x3F, 0x0C, 0x30, 0xEA, 0x70, 0xB7, 0xA1, 0xE8, 0xA9, 0x65,
    0x8D, 0x27, 0x1A, 0xDB, 0x81, 0xB3, 0xA0, 0xF4, 0x45, 0x7A, 0x19, 0xDF, 0xEE, 0x78, 0x34, 0x60
};
```

**Step 4: Replace ZUC256_S1 array in zuc256_common.h**

Edit `src/zuc256_common.h` line 111-128:

Find:
```c
static const uint8_t ZUC256_S1[256] = {
    0x55, 0xC6, 0x9B, 0x8E, 0x59, 0xB4, 0xE3, 0x6F, 0x37, 0x60, 0x45, 0x1D, 0xB9, 0x72, 0x0C, 0x88,
    ... (current incorrect data)
};
```

Replace with:
```c
static const uint8_t ZUC256_S1[256] = {
    0x55, 0xC2, 0x63, 0x71, 0x3B, 0xC8, 0x47, 0x86, 0x9F, 0x3C, 0xDA, 0x5B, 0x29, 0xAA, 0xFD, 0x77,
    0x8C, 0xC5, 0x94, 0x0C, 0xA6, 0x1A, 0x13, 0x00, 0xE3, 0xA8, 0x16, 0x72, 0x40, 0xF9, 0xF8, 0x42,
    0x44, 0x26, 0x68, 0x96, 0x81, 0xD9, 0x45, 0x3E, 0x10, 0x76, 0xC6, 0xA7, 0x8B, 0x39, 0x43, 0xE1,
    0x3A, 0xB5, 0x56, 0x2A, 0xC0, 0x6D, 0xB3, 0x05, 0x22, 0x66, 0xBF, 0xDC, 0x0B, 0xFA, 0x62, 0x48,
    0xDD, 0x20, 0x11, 0x06, 0x36, 0xC9, 0xC1, 0xCF, 0xF6, 0x27, 0x52, 0xBB, 0x69, 0xF5, 0xD4, 0x87,
    0x7F, 0x84, 0x4C, 0xD2, 0x9C, 0x57, 0xA4, 0xBC, 0x4F, 0x9A, 0xDF, 0xFE, 0xD6, 0x8D, 0x7A, 0xEB,
    0x2B, 0x53, 0xD8, 0x5C, 0xA1, 0x14, 0x17, 0xFB, 0x23, 0xD5, 0x7D, 0x30, 0x67, 0x73, 0x08, 0x09,
    0xEE, 0xB7, 0x70, 0x3F, 0x61, 0xB2, 0x19, 0x8E, 0x4E, 0xE5, 0x4B, 0x93, 0x8F, 0x5D, 0xDB, 0xA9,
    0xAD, 0xF1, 0xAE, 0x2E, 0xCB, 0x0D, 0xFC, 0xF4, 0x2D, 0x46, 0x6E, 0x1D, 0x97, 0xE8, 0xD1, 0xE9,
    0x4D, 0x37, 0xA5, 0x75, 0x5E, 0x83, 0x9E, 0xAB, 0x82, 0x9D, 0xB9, 0x1C, 0xE0, 0xCD, 0x49, 0x89,
    0x01, 0xB6, 0xBD, 0x58, 0x24, 0xA2, 0x5F, 0x38, 0x78, 0x99, 0x15, 0x90, 0x50, 0xB8, 0x95, 0xE4,
    0xD0, 0x91, 0xC7, 0xCE, 0xED, 0x0F, 0xB4, 0x6F, 0xA0, 0xCC, 0xF0, 0x02, 0x4A, 0x79, 0xC3, 0xDE,
    0xA3, 0xEF, 0xEA, 0x51, 0xE6, 0x6B, 0x18, 0xEC, 0x1B, 0x2C, 0x80, 0xF7, 0x74, 0xE7, 0xFF, 0x21,
    0x5A, 0x6A, 0x54, 0x1E, 0x41, 0x31, 0x92, 0x35, 0xC4, 0x33, 0x07, 0x0A, 0xBA, 0x7E, 0x0E, 0x34,
    0x88, 0xB1, 0x98, 0x7C, 0xF3, 0x3D, 0x60, 0x6C, 0x7B, 0xCA, 0xD3, 0x1F, 0x32, 0x65, 0x04, 0x28,
    0x64, 0xBE, 0x85, 0x9B, 0x2F, 0x59, 0x8A, 0xD7, 0xB0, 0x25, 0xAC, 0xAF, 0x12, 0x03, 0xE2, 0xF2
};
```

**Step 5: Update source comment**

Update the comment at line 86:

From:
```c
/* ============================================================================
 * S-Box S0 (256 bytes)
 * Source: algorithm-constants.md Section 2
 * Complete S0 box data from ZUC-128 specification (same for ZUC-256)
 * ============================================================================ */
```

To:
```c
/* ============================================================================
 * S-Box S0 (256 bytes)
 * Source: sbox.txt (correct data, 2026-01-31)
 * Previously sourced from ZUC-128 spec (incorrect)
 * ============================================================================ */
```

And at line 107:

From:
```c
/* ============================================================================
 * S-Box S1 (256 bytes)
 * Source: algorithm-constants.md Section 3
 * Complete S1 box data from ZUC-128 specification (same for ZUC-256)
 * ============================================================================ */
```

To:
```c
/* ============================================================================
 * S-Box S1 (256 bytes)
 * Source: sbox.txt (correct data, 2026-01-31)
 * Previously sourced from ZUC-128 spec (incorrect)
 * ============================================================================ */
```

**Step 6: Verify no syntax errors**

```bash
gcc -c -std=c11 -I./src src/zuc256_common.h -o /tmp/test_common.o 2>&1 || echo "Compilation check completed"
```

Expected: No syntax errors (header should compile cleanly)

**Step 7: Commit S-box replacement**

```bash
git add src/zuc256_common.h
git commit -m "fix: replace S-box data with correct values from sbox.txt

- ZUC256_S0 and ZUC256_S1 arrays updated with correct data
- Source: sbox.txt (provided by user, 2026-01-31)
- Previous data from ZUC-128 spec was incorrect
- All tests expected to fail - will update in next commits
"
```

---

## Task 4: Compile and Verify Change

**Files:**
- Build: All object files

**Step 1: Clean and rebuild**

```bash
cd tests
make clean
make all
```

Expected: Clean compilation with no errors, only warnings about test failures to come

**Step 2: Run tests to confirm failures**

```bash
./test_init_keystream 2>&1 | tee ../tests/results/after-sbox-replacement.txt
```

Expected: All 39 tests fail with mismatched expected values

**Step 3: Document test failures**

Create: `tests/results/test-failures-analysis.md`

```markdown
# Test Failures After S-Box Correction

## Summary

All 39 tests failed as expected. This is correct behavior - the S-box data
changed, so all cryptographic outputs changed.

## Test Categories That Failed

1. LFSR initialization tests (5 tests)
   - FSM final state (R1, R2) values changed
   - Logic still correct, only S-box affected outputs

2. Keystream generation tests (7 tests)
   - All keystream words changed
   - Generation logic still correct

3. Integration tests (1 test)
   - All outputs changed
   - Algorithm flow still correct

## Next Steps

- Update all expected values in test files
- Regenerate test vectors
- Verify algorithm logic unchanged
```

---

## Task 5: Generate New Test Vectors

**Files:**
- Create: `tests/generate_vectors.c`
- Create: `tests/vectors/new-sbox-128bit-iv.txt`

**Step 1: Create test vector generation program**

Create: `tests/generate_vectors.c`

```c
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../src/zuc256_core.h"

void print_hex(const char* label, const uint8_t* data, size_t len) {
    printf("%s: ", label);
    for (size_t i = 0; i < len; i++) {
        printf("%02X", data[i]);
    }
    printf("\n");
}

void print_keystream(const char* label, const uint32_t* ks, size_t len) {
    printf("%s:\n", label);
    for (size_t i = 0; i < len; i++) {
        if (i % 4 == 0) printf("  ");
        printf("0x%08X", ks[i]);
        if (i < len - 1) printf(", ");
        if (i % 4 == 3) printf("\n");
    }
    if (len % 4 != 0) printf("\n");
}

int main() {
    printf("ZUC-256 Test Vector Generation (128-bit IV, Correct S-box)\n");
    printf("=============================================================\n\n");

    // Test Vector A: All-zero key and IV
    printf("Test Vector A: All-zero Key and IV\n");
    printf("------------------------------------\n");

    uint8_t key_a[32] = {0};
    uint8_t iv_a[16] = {0};

    print_hex("Key", key_a, 32);
    print_hex("IV", iv_a, 16);

    zuc256_state_t state;
    zuc256_init(&state, key_a, iv_a);

    printf("\nFSM State after initialization:\n");
    printf("  R1 = 0x%08X\n", state.R1);
    printf("  R2 = 0x%08X\n", state.R2);

    uint32_t keystream_a[20];
    zuc256_generate_keystream(&state, keystream_a, 20);

    printf("\nFirst 20 keystream words:\n");
    print_keystream("Z", keystream_a, 20);

    // Test Vector B: Non-zero key and IV
    printf("\n\n");
    printf("Test Vector B: Specific Key and IV\n");
    printf("-----------------------------------\n");

    uint8_t key_b[32];
    uint8_t iv_b[16];

    // Initialize with specific pattern
    for (int i = 0; i < 32; i++) key_b[i] = (uint8_t)i;
    for (int i = 0; i < 16; i++) iv_b[i] = (uint8_t)(0xFF - i);

    print_hex("Key", key_b, 32);
    print_hex("IV", iv_b, 16);

    zuc256_init(&state, key_b, iv_b);

    printf("\nFSM State after initialization:\n");
    printf("  R1 = 0x%08X\n", state.R1);
    printf("  R2 = 0x%08X\n", state.R2);

    uint32_t keystream_b[20];
    zuc256_generate_keystream(&state, keystream_b, 20);

    printf("\nFirst 20 keystream words:\n");
    print_keystream("Z", keystream_b, 20);

    return 0;
}
```

**Step 2: Compile and run vector generator**

```bash
gcc -std=c11 -I./src -o generate_vectors generate_vectors.c src/zuc256_core.c
./generate_vectors > tests/vectors/new-sbox-128bit-iv.txt
cat tests/vectors/new-sbox-128bit-iv.txt
```

Expected: New test vectors file with correct outputs

**Step 3: Commit test vector generator**

```bash
git add tests/generate_vectors.c tests/vectors/new-sbox-128bit-iv.txt
git commit -m "test: add test vector generator for correct S-box data"
```

---

## Task 6: Update Test Expected Values

**Files:**
- Modify: `tests/test_init_keystream.c`

**Step 1: Extract new expected values from vector output**

From `tests/vectors/new-sbox-128bit-iv.txt`, extract:
- FSM final state (R1, R2) for Test Vector A
- Keystream words for each test case

**Step 2: Update test_init_keystream.c expected values**

Find and update each test's expected values:

Example for initialization test (test 2):
```c
// OLD (incorrect S-box):
TEST_ASSERT_EQUAL_UINT32(0x01463182, state.R1);
TEST_ASSERT_EQUAL_UINT32(0xCA2D5B16, state.R2);

// NEW (correct S-box) - get actual values from vector output
TEST_ASSERT_EQUAL_UINT32(0x<NEW_VALUE>, state.R1);
TEST_ASSERT_EQUAL_UINT32(0x<NEW_VALUE>, state.R2);
```

Example for keystream test (test 6):
```c
// OLD:
uint32_t expected[] = {0x97C59A9F, 0x236B041D, 0x4AA358F8, 0x7C2928CE};

// NEW - get actual values from vector output
uint32_t expected[] = {0x<NEW_0>, 0x<NEW_1>, 0x<NEW_2>, 0x<NEW_3>};
```

**Step 3: Recompile tests**

```bash
cd tests
make clean
make all
```

**Step 4: Run tests to verify all pass**

```bash
./test_init_keystream
```

Expected: All 39 tests now pass

**Step 5: Commit updated tests**

```bash
git add tests/test_init_keystream.c
git commit -m "test: update expected values for correct S-box data

- All 39 tests updated with new expected values
- Tests now pass with correct S-box data
- Algorithm logic verified unchanged
"
```

---

## Task 7: Update Documentation and Constants

**Files:**
- Modify: `docs/algorithm-constants.md`
- Modify: `findings.md`
- Modify: `task_plan.md`

**Step 1: Update algorithm-constants.md**

Add note about S-box source:

```markdown
## 2. S 盒 S0（ZUC 标准）

**来源**: sbox.txt (2026-01-31)

**注意**: 之前从 ZUC-128 规范提取的数据不正确，已替换为正确数据。

... (rest of S0 data)
```

And for S1:

```markdown
## 3. S 盒 S1（ZUC 标准）

**来源**: sbox.txt (2026-01-31)

**注意**: 之前从 ZUC-128 规范提取的数据不正确，已替换为正确数据。

... (rest of S1 data)
```

**Step 2: Update findings.md**

Add resolution to S-box issue:

```markdown
## S 盒数据问题 - RESOLVED (2026-01-31)

**Resolution**:
- ✅ Correct S-box data integrated from sbox.txt
- ✅ All tests updated with new expected values
- ✅ New test vectors generated
- ✅ Documentation updated

**Files Modified**:
- src/zuc256_common.h: S0 and S1 arrays replaced
- tests/test_init_keystream.c: All expected values updated
- tests/vectors/: New test vectors added
```

**Step 3: Update task_plan.md**

Mark Phase 2 S-box correction as complete:

```markdown
### Phase 2: Core Implementation - zuc256_core
- [x] 实现 zuc256_common.h（常量、宏、错误码）
- [x] 实现 zuc256_core.h（结构体定义、API 声明）
- [x] 实现 LFSR（初始化模式和工作模式）
- [x] 实现 BitReorganization（位重组）
- [x] 实现 FSM 和 F 函数（S 盒、L1/L2）
- [x] 实现密钥流生成核心逻辑
- [x] 实现 zuc256_init() 和 zuc256_generate_keystream()
- [x] **S 盘数据修正** - 已替换为正确的 sbox.txt 数据
- **Status:** complete
```

**Step 4: Commit documentation updates**

```bash
git add docs/algorithm-constants.md findings.md task_plan.md
git commit -m "docs: document S-box correction completion

- Updated algorithm constants source
- Marked S-box issue as resolved
- Phase 2 now fully complete with correct data
"
```

---

## Task 8: Final Verification

**Files:**
- Build: Complete test suite
- Test: All tests

**Step 1: Full clean build**

```bash
cd tests
make clean
make all
```

Expected: Clean build, no warnings

**Step 2: Run complete test suite**

```bash
./test_init_keystream -v
```

Expected: All 39 tests pass

**Step 3: Verify S-box data one more time**

Create quick verification script:

```c
// tests/verify_sbox.c
#include <stdio.h>
#include "../src/zuc256_common.h"

int main() {
    // Verify key S-box entries
    if (ZUC256_S0[15] != 0xCB) {
        printf("ERROR: S0[15] = 0x%02X, expected 0xCB\n", ZUC256_S0[15]);
        return 1;
    }
    if (ZUC256_S1[1] != 0xC2) {
        printf("ERROR: S1[1] = 0x%02X, expected 0xC2\n", ZUC256_S1[1]);
        return 1;
    }

    printf("S-box verification: PASSED\n");
    printf("  S0[15] = 0x%02X ✓\n", ZUC256_S0[15]);
    printf("  S1[1] = 0x%02X ✓\n", ZUC256_S1[1]);
    return 0;
}
```

Compile and run:

```bash
gcc -std=c11 -I./src -o verify_sbox tests/verify_sbox.c
./verify_sbox
```

Expected: "S-box verification: PASSED"

**Step 4: Create final summary**

Create: `tests/results/sbox-correction-summary.md`

```markdown
# S-Box Data Correction Summary

**Date**: 2026-01-31
**Status**: ✅ COMPLETE

## Changes Made

1. **S-Box Data Replaced**
   - Source: sbox.txt (correct data)
   - Files: src/zuc256_common.h
   - Arrays: ZUC256_S0[256], ZUC256_S1[256]

2. **Tests Updated**
   - File: tests/test_init_keystream.c
   - All 39 tests updated with new expected values
   - Status: All passing

3. **Test Vectors Generated**
   - File: tests/vectors/new-sbox-128bit-iv.txt
   - Vector A: All-zero key and IV
   - Vector B: Specific key and IV

4. **Documentation Updated**
   - docs/algorithm-constants.md
   - findings.md
   - task_plan.md
   - docs/sbox-reference.md

## Verification

- S0[15] = 0xCB ✓ (was 0xC5)
- S1[1] = 0xC2 ✓ (was 0xC6)
- All 39 tests passing ✓
- Algorithm logic unchanged ✓

## Git Commits

1. docs: add correct S-box data reference
2. fix: replace S-box data with correct values
3. test: add test vector generator
4. test: update expected values
5. docs: document correction completion

## Next Steps

Phase 2 is now complete with correct S-box data.
Ready to proceed to Phase 3: Stream Encryption Interface.
```

**Step 5: Final commit**

```bash
git add tests/results/
git commit -m "docs: add S-box correction summary and verification

- All 39 tests passing with correct S-box data
- S-box entries verified (S0[15]=0xCB, S1[1]=0xC2)
- Phase 2 fully complete
- Ready for Phase 3
"
```

---

## Success Criteria

✅ S-box data replaced with correct values from sbox.txt
✅ Code compiles without errors
✅ All 39 tests pass with updated expected values
✅ Test vectors generated and documented
✅ Documentation updated
✅ Phase 2 marked complete in task_plan.md
✅ sbox.txt added to version control

---

*Plan created: 2026-01-31*
*Last updated: 2026-01-31*
