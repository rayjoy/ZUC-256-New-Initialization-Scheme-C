# S-Box Reference Documentation

## Overview

This document describes the correct S-box data used in the ZUC-256 stream cipher implementation.

## Source File

**File:** `sbox.txt`
**Location:** `/home/ray/source/zuc256/sbox.txt`
**Date Provided:** 2026-01-31
**Status:** **Correct S-box data for ZUC-256**

## Data Format

- **Format:** Uppercase hexadecimal (e.g., `0x3E`, `0xCB`)
- **Structure:** C array initialization format
- **Total Values:** 512 hex values (256 for S0 + 256 for S1)
- **Data Type:** `u8` (unsigned 8-bit integer)

## Verification

Key verification points for data integrity:

### S0 Box (First S-box)
- **Array Name:** `S0[256]`
- **Sample Values:**
  - `S0[0] = 0x3E`
  - `S0[15] = 0xCB` ✓
  - `S0[255] = 0x60`

### S1 Box (Second S-box)
- **Array Name:** `S1[256]`
- **Sample Values:**
  - `S1[0] = 0x55`
  - `S1[1] = 0xC2` ✓
  - `S1[255] = 0x31`

## Usage in Codebase

The S-box data from `sbox.txt` is used in:

1. **Source File:** `src/zuc256_common.h`
   - Contains the S-box arrays used by the ZUC-256 algorithm
   - **Status:** Currently contains incorrect data (needs correction)
   - **Action Required:** Replace with data from `sbox.txt`

## History

### Data Correction (January 2026)

**Issue Identified:** Incorrect S-box data discovered in `src/zuc256_common.h`

**Resolution:**
1. User provided correct S-box data in `sbox.txt` (2026-01-31)
2. Original format was lowercase hexadecimal
3. Converted to uppercase for code style consistency
4. Backup created: `sbox.txt.lowercase.bak`
5. Verification completed: 512 hex values confirmed
6. Reference documentation created (this file)

**Correction Plan:**
- Task 1: Format conversion and file preparation ✓ (COMPLETED)
- Task 2: Data replacement in source files (PENDING)
- Task 3: Testing and validation (PENDING)

## Verification Commands

To verify the S-box data integrity:

```bash
# Count total hex values (should be 512)
grep -o '0x[0-9A-F]\{2\}' sbox.txt | wc -l

# Check specific known values
grep "0xCB" sbox.txt  # S0[15]
grep "0xC2" sbox.txt  # S1[1]
```

## Technical Notes

### ZUC-256 S-Box Specification

The ZUC-256 algorithm uses two 256-byte S-boxes (S0 and S1) as substitution tables in the nonlinear function F. These S-boxes are critical for the cryptographic security of the algorithm.

**Important:** The S-box values must be exact. Any deviation from the specified values will result in incorrect cipher output and security vulnerabilities.

### Format Standardization

- Uppercase hex format chosen for consistency with C code style
- All hex values use `0x` prefix (lowercase 'x', uppercase digits)
- Array initialization follows C syntax for easy integration

## References

- ZUC-256 Algorithm Specification
- GSMA TSA Stream Cipher ZUC-256 (Version 1.1)
- Related Documentation: `docs/algorithm-constants.md`

---

**Document Version:** 1.0
**Last Updated:** 2026-01-31
**Author:** ZUC-256 Project Team
**Status:** Active Reference
