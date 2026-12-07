<div align="center">

# Molybdenum Studios
## 9-Sensor Line Follower Array

**A nine-channel infrared reflective sensor array for line-following robots.**

[![Buy Now](https://img.shields.io/badge/BUY%20NOW-Molybdenum%20Studios-0A2540?style=for-the-badge)](https://molybdenum-studios-store.vercel.app/products/array)

<!-- BUY BUTTON: to change the destination, replace the URL inside the (...) above. -->

![Hardware](https://img.shields.io/badge/type-hardware%20documentation-1F6FEB)
![Controllers](https://img.shields.io/badge/controllers-Arduino%20Nano%20%7C%20ESP32%20%7C%20ESP32--S3-0A2540)
![Sensors](https://img.shields.io/badge/sensors-9-1F6FEB)
![License](https://img.shields.io/badge/license-to%20be%20selected-lightgrey)

</div>

---

## Table of Contents

1. [Product Gallery](#product-gallery)
2. [Where to Buy](#where-to-buy)
3. [Resources and Links](#resources-and-links)
4. [Product Overview](#product-overview)
5. [Key Features](#key-features)
6. [Supported Controllers](#supported-controllers)
7. [Getting Started](#getting-started)
8. [Repository Contents](#repository-contents)
9. [Applications](#applications)
10. [Contributing](#contributing)
11. [License](#license)
12. [Manufacturer](#manufacturer)

---

## Product Gallery

Renders and drawings are labelled as such. Add new images to `Product-Images/` and run `python scripts/generate_readme_gallery.py` to refresh this section.

<!-- GALLERY:START -->

|   |   |
|---|---|
| ![Mechanical drawing with dimensions (mm)](Product-Images/mechanical-drawing.png)<br><sub>Mechanical drawing with dimensions (mm)</sub> | ![Product image: array with packaging and leaflet](Product-Images/product-image-01.jpg)<br><sub>Product image: array with packaging and leaflet</sub> |
| ![Product image: 9-sensor array, angled view](Product-Images/product-image-02.jpg)<br><sub>Product image: 9-sensor array, angled view</sub> | ![3D render: front side](Product-Images/product-render-01.png)<br><sub>3D render: front side</sub> |
| ![3D render: alternate view](Product-Images/product-render-02.png)<br><sub>3D render: alternate view</sub> | ![3D render: front side, alternate angle](Product-Images/product-render-03.png)<br><sub>3D render: front side, alternate angle</sub> |
| ![3D render: rear side](Product-Images/product-render-rear.png)<br><sub>3D render: rear side</sub> | ![3D render: side profile](Product-Images/product-render-side.png)<br><sub>3D render: side profile</sub> |

<!-- GALLERY:END -->

---

## Where to Buy

<div align="center">

[![Buy the 9-Sensor Array](https://img.shields.io/badge/BUY%20THE%209--SENSOR%20ARRAY-Visit%20our%20website-0A2540?style=for-the-badge)](https://molybdenum-studios-store.vercel.app/products/array)

</div>

<!-- BUY LINK SLOT: replace the URL above with your final store / product page when it is ready. -->

---

## Resources and Links

Rows marked **Link coming soon** are placeholders. To fill one in, replace the text with a Markdown link, for example `[Datasheet (PDF)](Datasheet/9-Sensor-Array-Datasheet.pdf)`.

| Resource | Link |
|---|---|
| User manual (PDF) | [Download User Manual](Manual/ROBOCal_9-Sensor_Array_User_Manual_VisibleLight_FIXED.pdf) |
| Datasheet (PDF) | [Download Datasheet](Datasheet/ROBOCal_MS-R9IR-V1_Datasheet.pdf) |
| Arduino Nano + multiplexer application note | [Arduino Nano Documentation](Circuits/Arduino-Nano/) |
| Companion app | [ROBOCal Line Follower Controller](https://molybdenum-studios-store.vercel.app/software/robocal-line-follower-robot-controller) |
| Example code / firmware | [Firmware and Example Code](Code/) |
| Website | [Molybdenum Studios](https://molybdenum-studios-store.vercel.app/) |
| Support / contact | [molybdenum.studios.teams@gmail.com](mailto:molybdenum.studios.teams@gmail.com) |
| Instagram | [@molybdenum.studios](https://www.instagram.com/molybdenum.studios/) |

---


## Product Overview

The **Molybdenum Studios ROBOCal 9-Sensor Array** is a nine-channel reflective sensing module designed for line-following robots, autonomous mobile robots, and robotics development projects. It provides a wider sensing area and more detailed line-position information than conventional 3-sensor and 5-sensor arrays.

Unlike traditional infrared-based reflective sensor modules, ROBOCal uses **visible white-light emitters** paired with individual light-sensitive receivers. Each sensing channel illuminates the surface beneath the board and detects the reflected light, allowing the connected microcontroller to distinguish between different surface conditions, such as a dark line on a white background.

### Nine Independent Sensing Channels

The array features nine sensing channels arranged in a straight line, with approximately **15 mm centre-to-centre spacing** between adjacent sensors. This arrangement provides a broad detection area, allowing a robot to detect line positions, track deviations, curves, and intersections more effectively.

Each channel provides an individual analog output, giving the microcontroller access to the readings from all nine sensing positions. These readings can be processed using different line-following algorithms, including proportional (P), proportional-derivative (PD), and proportional-integral-derivative (PID) control.

### Visible White-Light Sensing

ROBOCal uses dedicated white-light emitters and light-sensitive receivers for reflective surface detection. The emitters illuminate the track, while the receivers measure the reflected light.

This sensing arrangement allows the controller to distinguish between dark and light surfaces through analog readings. Actual readings depend on surface reflectivity, sensor mounting height, ambient lighting, and calibration.

### Emitter Control

The array includes a dedicated **L (Light Control)** input that allows the connected microcontroller to switch the sensing emitters ON or OFF.

This feature provides additional flexibility during development, testing, and calibration. The board also includes an optional solder-jumper bypass for keeping the emitters permanently powered when external control is not required.

### Designed for Multiple Controllers

ROBOCal is designed to work with different embedded platforms, including ESP32-S3, ESP32 DevKit, and Arduino Nano with an external analog multiplexer.

The nine individual analog outputs allow developers to integrate the array into custom robot controllers and implement their own sensing, calibration, and motion-control algorithms.

### Built for Robotics Development

Whether used in university projects, robotics competitions, educational platforms, or autonomous mobile robots, the ROBOCal 9-Sensor Array provides a practical sensing platform for developing more responsive and accurate line-following systems.

**Developed and manufactured by Molybdenum Studios.**

---

## Key Features

- **9 Independent Sensing Channels:** Nine individual reflective sensing channels for detailed line-position detection.
- **Visible White-Light Sensing:** Dedicated white-light emitters paired with light-sensitive receivers for reflective surface detection.
- **15 mm Sensor Spacing:** Approximately 15 mm centre-to-centre spacing between adjacent sensing channels for a wide detection area.
- **9 Analog Outputs:** Individual analog output from each sensing channel for real-time surface measurement and processing.
- **Dedicated Emitter Control:** Onboard `L` control input allows the microcontroller to switch the sensing emitters ON or OFF.
- **Emitter Bypass Jumper:** Optional solder-jumper configuration for keeping the emitters permanently powered without external control.
- **5 V Operating Voltage:** Designed for operation with a 5 V supply.
- **Multiple Controller Compatibility:** Supports ESP32-S3, ESP32 DevKit, and Arduino Nano with an external analog multiplexer.
- **PID Control Compatibility:** Suitable for implementing P, PD, and PID-based line-following algorithms.
- **Wide-Area Line Detection:** Nine sensing positions help detect line deviations, curves, and intersections.
- **Robotics Development Ready:** Suitable for educational robotics, university projects, competitions, and autonomous mobile robots.
- **Developer-Friendly Documentation:** Includes hardware documentation, circuit diagrams, a user manual, datasheet, and companion software.
- **Individually Tested Hardware:** Each manufactured board is tested to help ensure reliable operation before distribution.
- **Designed and Manufactured by Molybdenum Studios:** Original product development, PCB design, and hardware manufacturing.


Items still requiring confirmation (supply current, sensor output voltage range, sensing height) are listed in the manual and datasheet placeholders rather than guessed here.

---

## Supported Controllers

| Controller | Circuit diagram | Documentation |
|---|---|---|
| ESP32-S3 (recommended) | [Diagram](Circuits/ESP32-S3/circuit-diagram.png) | [Wiring notes](Circuits/ESP32-S3/README.md) |
| ESP32 DevKit | [Diagram](Circuits/ESP32-DevKit/circuit-diagram.png) | [Wiring notes](Circuits/ESP32-DevKit/README.md) |
| Arduino Nano (+ analog multiplexer) | [Diagram](Circuits/Arduino-Nano/circuit-diagram.png) | [Wiring notes](Circuits/Arduino-Nano/README.md) |

Each controller has its own folder because analog inputs, voltage levels and usable GPIOs differ. Do not copy wiring between them.

---

## Getting Started

1. **Select your controller.** The ESP32-S3 can read all nine sensors directly on ADC1. The classic ESP32 and Arduino Nano have limitations described in their folders.
2. **Open the matching wiring diagram** from the table above.
3. **Connect the array** using the pin table in that folder's README. Only pin assignments marked as supplied are documented; anything marked *to be confirmed* must be checked before wiring.
4. **Power the array** only within the limits in the user manual (5 V operating voltage) and confirm polarity first.
5. **Test the outputs.** Read all nine analog values with the emitters on (via `L` or the bypass jumper) over a white surface and a dark line.
6. **Calibrate and integrate.** Follow the calibration procedure and the robot-integration guidance in the [user manual](Manual/User-Manual.pdf), then mount the array at a height you have tested.

---

## Repository Contents

| Folder / file | Contents |
|---|---|
| `Product-Images/` | Product images, 3D renders and the mechanical drawing |
| `Circuits/` | One sub-folder per controller with its diagram (PNG and PDF) and wiring notes |
| `Code/` | Contain Example Firmware |
| `Manual/` | User manual |
| `Datasheet/` | Datasheet (to be added) |
| `scripts/` | `generate_readme_gallery.py` (refresh the gallery) and `check_repo.py` (check files and links) |

Run the checks with:

```bash
python scripts/check_repo.py
```

---

## Applications

- Line-following robots
- Robotics competitions
- Educational robotics projects
- Embedded systems experimentation
- Autonomous mobile robots
- Maze-solving robots and edge / track detection

---


## PCB Manufacturing Partner – NextPCB

Special thanks to [NextPCB](https://www.nextpcb.com/) for sponsoring the PCBs and supporting the hardware manufacturing of the ROBOCal 9-Sensor Array. Their contribution helped turn this project from a PCB design into a physical, manufactured product.


---

## Contributing

Corrections and improvements to the documentation are welcome. Please open an issue describing the problem, or a pull request with your change. For hardware facts (pinouts, ratings), include the source so it can be verified.

---

## License and Intellectual Property

**Copyright © 2026 Molybdenum Studios. All Rights Reserved.**

The ROBOCal 9-Sensor Array repository, including its source code, firmware, PCB designs, schematics, circuit diagrams, documentation, photographs, graphics, and other original materials, is the intellectual property of **Molybdenum Studios**.

This repository is publicly accessible for documentation and reference purposes only. Public availability does not grant permission to copy, reproduce, modify, redistribute, publish, or commercially exploit its contents.

### Restrictions

Without prior written authorization from Molybdenum Studios, you may not:

- Copy, reproduce, or redistribute any part of this repository.
- Use, incorporate, or adapt the source code or firmware in commercial products.
- Sell, sublicense, or commercially distribute the code, designs, or their derivatives.
- Replicate, manufacture, or commercially exploit the PCB designs or hardware documentation.
- Publish modified or derivative versions of the original materials.
- Claim ownership or authorship of any original work contained in this repository.
- Remove or alter copyright notices and intellectual property attributions.

### Personal and Educational Use

Viewing this repository for learning, research, and educational reference is permitted.

Such access does not grant a license to reproduce, modify, redistribute, manufacture, or commercially use the repository's materials.

### Commercial Licensing and Permissions

Businesses, manufacturers, developers, educational institutions, and other organizations interested in licensing, reproducing, integrating, or commercially using any part of this project must obtain prior written permission from Molybdenum Studios.

For licensing inquiries and permissions, contact:

**Email:** molybdenum.studios.teams@gmail.com

### Third-Party Components

Third-party libraries, tools, and components referenced in this repository remain subject to their respective owners' licenses and terms. This notice does not claim ownership over third-party intellectual property.

### Legal Notice

Unauthorized use, reproduction, distribution, or commercial exploitation of protected materials may constitute copyright infringement and may result in legal action under applicable intellectual property laws.

**All Rights Reserved.**

**Molybdenum Studios**

---

## Manufacturer

**Molybdenum Studios**

Product documentation and hardware design repository.
