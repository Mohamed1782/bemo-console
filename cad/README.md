# BEMO case (CadQuery)

Two-shell handheld case (back / front, lap joint, 4× M2.5×14 self-tapping screws), a separate display
bezel, a fit coupon and small decorative inlays. Designed to print **without supports**.

```sh
pip install -r requirements.txt
python case.py      # writes stl/, step/, report.json and prints the interference check (all 0.0 mm³)
python plates.py    # packs PLATE1_shells.stl and PLATE2_small_parts.stl
python render.py    # preview/*.png (needs vtk with offscreen rendering)
python colors.py    # preview/color_combos.png
```
Run the scripts from this folder. All dimensions that were measured on the real parts are at the top of
`case.py` and tagged `[MEASURE]` / `[PHOTO]`. `BEMO_Case_v2_Build_Sheet.pdf` has the stack-up, print settings
and the measure-these table.

## Status
- v2 was printed once: shells fit, but the **bezel was too tall** and was trimmed by hand, and the USB-C
  holder needs fixing from inside.
- `DISPLAY_TOP` (21.5 mm) and `USB_W × USB_H` came from photos (±1.5 / ±0.7 mm). **Measure the real display
  with a caliper (board top face → glass) before printing the next version**, and print `coupon.stl` first.
- Overall size 83.2 × 103.2 × 32.5 mm. Thickness is driven by the display sitting on headers above the DIP-40.
- Colours used: mint shells, oil-green small parts.
