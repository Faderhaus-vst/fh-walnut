# Preset packs

A pack is one file, `<id>.fhpack`: a ZIP with `pack.json` and any number of `.pbpreset` files. FH Walnut 0.2.0 and newer reads packs from

`<Documents>/Faderhaus/Presets/FH Walnut/Packs`

directly, without unpacking. The folder is checked when a preset list opens and every second while the preset browser is open, so a file placed there by a website download, by hand or by an app appears without a restart. Installing means copying the file to `Packs/<id>.fhpack`, removing means deleting it. A folder with a `pack.json` inside `Packs` works as well.

| Field | Meaning |
| --- | --- |
| `id` | `a-z`, `0-9`, `-`, up to 40 characters. Same id: the higher `version` wins |
| `product` | `fh-walnut` |
| `name`, `author`, `description` | shown in the browser |
| `code` | 2 to 5 letters or digits, short label for apps and websites |
| `version` | version of the pack |
| `requires` | oldest FH Walnut version that knows all controls used |

A preset is a file saved in FH Walnut. Its name is the file name. For a pack, add the attributes `category` (`Classic`, `Sub`, `Funk`, `Acid`, `Reese`, `Retro 80s`, `Pluck`, `Growl`, `Wobble` or `Soft`) and, if you like, `description` to the `WALNUT` element.

Limits: 16 KB for `pack.json`, 512 KB per preset, 1000 presets per pack. Files that cannot be read are skipped.
