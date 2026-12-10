# Game Design

## Overview

A single-player, third-person, post-apocalyptic action-horror game set in 2090. The presentation aims for AAA-inspired visuals and a cinematic atmosphere. The scope is 15–30 minutes of gameplay within a 15-day development target.

## Story

In 2026, an asteroid brings a fictional alien virus to Earth. Over the next 64 years, it evolves into a seemingly incurable infection. By 2090, civilian technology has largely stopped advancing. Essential survival technology has continued to develop.

## World and art direction

The cities retain their 2026-era architecture and infrastructure. Vegetation grows through cracked roads around abandoned vehicles and damaged buildings. Moisture, moss, and water leaking into interiors give the environments a realistic, gritty look. Limited futuristic survival equipment, protective clothing, and filtration masks reflect the advances made since the outbreak.

## Enemy stages

| Stage | Movement | Protection | Invisibility |
| --- | --- | --- | --- |
| 1 | Fast | Unarmored | 5–7 seconds |
| 2 | Medium speed | Partial biological shield | 2–3 seconds |
| 3 | Slow | Heavy shielding | None |

During invisibility, subtle visual distortion and distinctive spatial audio give players cues to an enemy’s position. All enemy abilities are fictional game mechanics.

## Gameplay

- The three fictional weapon classes are assault rifle, shotgun, and pistol.
- Combat uses abstract damage and shield mechanics. Exact balancing values are TBD.
- In enclosed environments, fictional contamination mist makes the protective mask part of gameplay. Contamination effects and mask tuning are TBD.

## Level progression

| Segment | Design |
| --- | --- |
| Opening cinematic | A 30–60 second introduction explaining the asteroid and the history of the infection. |
| Level 1 | Introduce basic gameplay through encounters with Stage 1 enemies. |
| Level 2 | Increase the intensity with Stage 1 and Stage 2 enemies. |
| Level 3 | Feature Stage 2 and Stage 3 enemies. |
| Level 4 | Bring all three enemy stages into a dark, enclosed horror environment with contamination mist. |
| Ending cinematic | Reveal a discovery suggesting that the virus may still be defeated. |

## Development and performance

- Prefer interconnected zones to four large independent maps.
- Reuse assets and existing Unreal Engine systems wherever possible. Build reusable C++ systems with Blueprint integration in Unreal Engine 5.8.4.
- Implement one feature at a time. Prioritize atmosphere, gameplay quality, and performance within the 15-day scope.
- Target 60 FPS on an i7-14650HX, RTX 5060 Laptop GPU (115 W), and 16 GB of RAM. Confirm the target through performance testing.

## Open decisions (TBD)

- Game title and protagonist.
- Exact city and zone locations.
- Exact damage, shield, encounter, contamination, and mask balancing values.
- The discovery shown in the ending cinematic.
