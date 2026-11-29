# emu2413 v1.6.4 upstream provenance

Source: https://github.com/digital-sound-antiques/emu2413 (read-only retrieval of public upstream source; no access to CipherSMS GitHub). Copyright Mitsutaka Okazaki; MIT license preserved verbatim in LICENSE. Original Git blob SHA-1s and byte SHA-256s verified before the local patch:

| File | Git blob SHA-1 | SHA-256 |
|---|---|---|
| emu2413.c | cef17c32f67a88df381e08168e5820984de7e936 | 35d492c180320bd473ece0fddca771ef54d9b25884a094468560f865f540abe5 |
| emu2413.h | fd28df846c6fb277cfc96e6c510c788453b554c1 | 24d132a37fbc28426d24db90954f723b477d37277aae03db77c7dac8c4a637e3 |
| LICENSE | df4ae1cbb9b0d0e4ccec521bc1775e52465414c1 | 8fb093f26ed0d78c8ca033bbec7063ac5b34c5d2475e6bd121d03ccfaaf2355f |

Local change: lookup_exp_table multiplies the signed value by 2 instead of shifting a potentially negative value left, avoiding C undefined behavior. The native adapter clocks the synthesis once per 72 CPU T-states, limits AM phase to its periodic equivalent to avoid signed overflow in long sessions and clears inactive melody/rhythm output groups. No vendor raw-pointer save-state APIs are used. The host serializes bounded scalar state and reconstructs derived pointers.
