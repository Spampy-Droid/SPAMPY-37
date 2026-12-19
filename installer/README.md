# SPAMPY 37 Installer

Browser installer for **SPAMPY 37 r11.1** on the M-VAVE SMK-37 Elite and Pro.

Open the published page in Chrome or Edge, connect the keyboard with a USB data cable, and switch it on. The page reads the connected model and only offers its matching package:

- SMK-37 Elite → SPAMPY 37 Elite r11.1
- SMK-37 Pro → SPAMPY 37 Pro r11.1

Before writing, the page verifies the downloaded package and offers a complete backup. It never offers the Pro package to an Elite, or the Elite package to a Pro.

## Safety

The first **Prepare SPAMPY 37 install** step starts a temporary M-Flasher helper from RAM. It leaves the installed firmware, presets and settings unchanged and automatically returns to the firmware after five minutes without activity. The final install is always a separate, explicit action.

Keep M-Flasher available as a recovery tool. Do not disconnect the keyboard while the page says it is writing.

## Credits and licence

The browser communication and safe backup/install tools are based on the MIT-licensed [M-Flasher](https://github.com/aitemdetudodigital/m-flasher-Smk37) web tools by Julius Vitkauskas; its licence is included in [M-FLASHER-LICENSE](M-FLASHER-LICENSE).

SPAMPY 37 firmware source is GPL-3.0; see the repository [LICENSE](../LICENSE).
