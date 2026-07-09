---
title: Ventilation Cards
description: Control an ERV or HRV ventilation unit with mode buttons, a speed slider, live readings, and a filter reset from an EspControl panel.
---

# Ventilation

Ventilation cards control an ERV or HRV (heat/energy recovery ventilator) from one full-screen view. The card works with units that appear in Home Assistant as a mode select (`select` or `input_select`) or as a `fan` with preset modes, and can optionally bind a speed number, live sensor readings, and a filter reset button.

## Setting Up a Ventilation Card

1. Open the panel's setup page and choose **Ventilation** in the card picker.
2. Pick the **mode entity** — the select or fan that switches your unit's mode.
3. In **Visible Modes**, list the modes to show as buttons, separated by `|`. Add a friendly label with `=`, for example: `off|min|max|int=Cycle|turbo`. Only listed modes appear.
4. Optionally set a **Speed Entity** (a `number` or `input_number`) to get a speed slider.
5. Optionally list **Readings** — up to six sensors shown live, one per line, with an optional label: `sensor.erv_intake_temperature=Intake`.
6. Optionally set a **Filter Life Sensor** and a **Filter Reset Button** (`button` or `input_button`) to show remaining filter life with a confirmation-protected reset.

## How It Works on the Panel

The tile shows your icon, label, and the current mode. Tapping it opens a full-screen control with a button per visible mode (the active one is highlighted), the speed slider, your readings, and the filter row. Sections you leave unconfigured do not appear. The reset button always asks before firing.

::: info Requires Home Assistant actions
Mode buttons, the speed slider, and filter reset call Home Assistant actions. Allow actions for the panel in Home Assistant for them to work.
:::
