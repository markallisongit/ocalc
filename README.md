![Sumly in Standard, Scientific and Convert modes](docs/sumly.png)

# Sumly

A native C++17 and Qt Quick calculator for Omarchy. Open **Sumly** from the launcher or run `sumly`. Each tab keeps its own input. The two calculators share a memory register and the last 50 completed calculations. Select a history row to reuse its result. Closing the window clears everything.

- **Standard** works left to right. For example, 2 + 3 × 4 gives 20. For a 15% tip, enter 80 + 15 % = to get 92.
- **Scientific** uses operator precedence, so 2 + 3 × 4 gives 14. Enter the number first for functions such as sine and square root. Use DEG/RAD to change angle units and 2nd for inverse trig and the exponential function. Enter powers with xʸ.
- **Convert** covers length, speed, temperature, mass, volume, area, time, data, energy, pressure, angle and power. Select a category, choose the units, then enter a value. ⇅ reverses the units. Copy takes the converted value.

Calculations use double precision. Ordinary results show up to 14 significant digits and conversions up to 10. Rounding may affect the last digits. Unit symbols follow common conventions, with US and UK gallons distinguished, mechanical horsepower and a 4,184 joule kilocalorie.

The app watches Omarchy's palette, shell text size and Hyprland rounding without polling. [See the 24 stock themes](docs/themes.png). Interface translations include English, Danish and Arabic. Numbers use a decimal point and input also accepts a comma.

## Keyboard

| Keys | Action |
| --- | --- |
| Ctrl+1 / Ctrl+2 / Ctrl+3 | Standard / Scientific / Convert |
| Digits, decimal, + - * / % | Enter a calculation |
| ^ ( ) | Powers and grouping in Scientific |
| Enter, = or Space | Evaluate |
| Backspace / Delete / Esc | Erase digit / clear entry / clear calculation or dismiss popup |
| F9 | Change sign |
| Ctrl+C / Ctrl+V | Copy result / paste a number |
| Ctrl+H | Show history |
| Ctrl+U / Ctrl+F / Ctrl+T | Pick category / source / destination in Convert |
| F1 or ? | Shortcuts |
| Ctrl+Q or Ctrl+W | Quit |

## Build and install

On Omarchy use base-devel, cmake, qt6-base, qt6-declarative and qt6-svg. The test suite needs a local Unix socket for its simulated Hyprland service.

```sh
bin/test
cmake --install build --prefix "$HOME/.local"
```
