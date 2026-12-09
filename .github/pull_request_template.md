## What / why

## How tested
- [ ] builds without new warnings; `ctest --test-dir build -C Release` passes
- [ ] DSP changes: checked with (test signal, pink noise, null test against the old behaviour, ...)
- [ ] GUI changes: screenshot attached (`scripts/screenshots.sh`)
- [ ] parameter IDs and ranges unchanged (saved projects still load)
- [ ] commits signed off (`git commit -s`)
