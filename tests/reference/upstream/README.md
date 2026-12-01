# Reference RNG sources (stock copies)

Stock copies of the reference generators from <https://prng.di.unimi.it/>.
The tests use them as ground-truth oracles. The build reads these committed
files and never downloads them. Do not edit these files. To update, replace
them with byte-identical copies from upstream and update the hashes below.

Fetched 2026-12-01.

| file | source URL | sha256 | license |
| --- | --- | --- | --- |
| splitmix64.c | <https://prng.di.unimi.it/splitmix64.c> | 920282fcf60da413d5d823b4049b4962db16816de59d5cc63507d816f2938742 | Written in 2015 by Sebastiano Vigna. Public domain dedication; permission to use, copy, modify, and/or distribute with or without fee. |
| xoshiro256plusplus.c | <https://prng.di.unimi.it/xoshiro256plusplus.c> | c60fa97279fea9da87b0ffa047eccb6f85d66102ce559aaed8bb5a7217809919 | Written in 2019 by David Blackman and Sebastiano Vigna. Public domain dedication; permission to use, copy, modify, and/or distribute with or without fee. |
| f2x.c | <https://prng.di.unimi.it/f2x.c> | 62e9b22bd882c6dade29a57cabcd079abf83522218415e3e9a95a4e6086dac99 | Written in 2026 by Sebastiano Vigna. Public domain dedication; permission to use, copy, modify, and/or distribute with or without fee. |
| MWC64X_32.c | <https://prng.di.unimi.it/MWC64X_32.c> | a64107922c3d485b7dc00f5fe4af6e1013591d15b94b506c2cb6c5e9074560ea | Written in 2026 by Sebastiano Vigna. Public domain dedication; permission to use, copy, modify, and/or distribute with or without fee. |
| mp.c | <https://prng.di.unimi.it/mp.c> | 0d798ca5590a6cab556e1e029e6a9ced013ece437984ff74904dd1054b206255 | Written in 2023 by Sebastiano Vigna. Public domain dedication; permission to use, copy, modify, and/or distribute with or without fee. |

Each file carries the full copyright and permission header at its top.

Include dependencies between the files: `xoshiro256plusplus.c` includes
`f2x.c`, and `MWC64X_32.c` includes `mp.c`. Keep the whole set together.
