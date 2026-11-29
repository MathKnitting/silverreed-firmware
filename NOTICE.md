# Notices

silverreed-firmware is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free
Software Foundation, either version 3 of the License, or (at your option) any
later version (`GPL-3.0-or-later`). It is distributed WITHOUT ANY WARRANTY.
See [LICENSE](./LICENSE) for the full text.

## AYAB firmware

Parts of this firmware are adapted from the
[AYAB firmware](https://github.com/AllYarnsAreBeautiful/ayab-firmware),
licensed under the GNU GPL, version 3 or (at your option) any later version:

- `lib/silverreed/src/communication/ayab.cpp` and `ayab.h`, from AYAB's
  `com.cpp` and `com.h`
- the bit lookup in `lib/silverreed/src/pattern.cpp`, from AYAB's `knitter.cpp`

Original Work Copyright 2013-2015 Christian Obersteiner, Andreas Müller\
Modified Work Copyright 2020-3 Sturla Lange, Tom Price\
<http://ayab-knitting.com>

These parts have been modified for Silver Reed machines since January 2025. See
the Git history for details.

The `CRC8` function in `ayab.cpp` comes from AYAB, which bases it on
<https://www.leonardomiliani.com/en/2013/un-semplice-crc8-per-arduino/> and
describes that code as released under the GNU GPL 3.0 license.

## Earlier MIT notice

Versions up to and including 1.4.4 were published with the following license
notice. It is kept here for any material it covers:

```text
MIT License

Copyright (c) 2022 arduino

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
