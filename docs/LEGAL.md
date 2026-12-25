# Legal notes

This file records what this repository is, what it contains, and how the
information in it was obtained. It is the author's own account and
understanding. **It is not legal advice**, and nothing here is a statement
about what the law allows anyone else to do.

## Independent and unofficial

This is a personal, non-commercial project by a private individual. It is
not affiliated with, authorised, sponsored or endorsed by Apple Inc.

Apple, Mac, MacBook Air, macOS, True Tone, Liquid Retina and ColorSync are
trademarks of Apple Inc. They are used here only to say which product this
project is about.

## What this repository contains, and does not contain

It contains:

- Source code written for this project.
- Notes and measurements made by the author on the author's own computer.
- Names of system properties, settings and functions, and numeric values
  read from the author's own device, cited as facts needed to explain how
  the tool works.

It does not contain:

- Any Apple source code, object code, firmware or framework binary.
- Any decompiled, disassembled or otherwise translated Apple code.
- Any Apple-supplied file, such as a display colour profile.
- Any dump of the contents of Apple software. The string listings produced
  by `tools/dumpstr` during the investigation are excluded by `.gitignore`
  and were never committed.

## How the information was obtained

Everything in [FINDINGS.md](FINDINGS.md) comes from observing a lawfully
licensed copy of macOS running normally on the author's own MacBook Air:

- reading the I/O Registry with the `ioreg` tool that ships with macOS;
- running Apple's own `corebrightnessdiag` diagnostic that ships with macOS;
- reading the names of properties, settings and functions exposed by
  system libraries as they are loaded by the operating system;
- writing values to registry properties that macOS lets an ordinary,
  unprivileged user process write, and observing what happens;
- reading and changing settings of the system's brightness service through
  the interface that service offers to user processes;
- measuring the computer's own power draw and temperature sensors.

No Apple code was decompiled or disassembled. No protection mechanism was
bypassed, removed or disabled: System Integrity Protection stayed on, no
kernel extension was loaded, no system file or firmware was modified, and
no administrator rights were used. The tool changes a setting on hardware
the user owns; it does not copy, alter or redistribute Apple software.

## The legal basis the author relies on

The author lives in Germany. The author's understanding is that the
observation described above is covered by:

- **Directive 2009/24/EC, Article 5(3)**: a person with a right to use a
  copy of a program may observe, study or test its functioning to
  determine the ideas and principles behind it, while performing acts they
  are entitled to do. **Article 8** makes contract terms contrary to that
  provision void.
- **German Copyright Act (UrhG), section 69d(3)**, which implements the
  same right, and **section 69g(2)**, under which contract terms that
  conflict with section 69d(3) are void.
- **CJEU, SAS Institute v World Programming (C-406/10)**, which held that
  the functionality of a program is not a form of expression protected by
  copyright.

The decompilation rules (Article 6 of the Directive, section 69e UrhG) are
not relied on, because nothing was decompiled.

Apple's software licence for macOS restricts reverse engineering. The
versions of that licence the author has seen limit the restriction to the
extent permitted by applicable law. The author has not obtained a legal
opinion on how these provisions apply here, and laws differ by country.

## For anyone who uses this

You are responsible for checking that using this software is lawful where
you are and is compatible with the licence terms that apply to your copy
of macOS. See the disclaimer in the [README](../README.md) for the risks to
hardware and warranty. The software is provided under the MIT licence,
without warranty of any kind; see [LICENSE](../LICENSE).

## For rights holders

If you believe something in this repository infringes your rights, please
open an issue on the repository describing the material and the concern.
The author will respond and, where the concern is justified, remove or
change the material promptly.
