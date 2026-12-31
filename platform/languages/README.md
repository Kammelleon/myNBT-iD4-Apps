# Languages

The apps show English on the NBT, or the language chosen in the Apps Manager when they are installed. Each language is one
file here, and every app uses the same files.

```json
{
  "name": "Polski",
  "font": "sofia",
  "words": { "Boost": "Doładowanie", "Map #": "Mapa #" },
  "apps": { "boost-and-torque": { "Boost": "Boost" } }
}
```

- `words` has the English phrase and its translation. A phrase without a translation stays English.
- `#` stands for a number. "Map 3" is looked up as `Map #`, and the numbers return in the same order.
- A phrase in capitals, such as `BOOST`, uses the entry `Boost` unless it has one of its own.
- `apps` has other words for one app, for a shorter form where there is less room.
- `font` is needed only for letters that Saira Condensed lacks: `sofia` for Cyrillic, `noto-sc` for Chinese, `noto-jp` for
  Japanese and `noto-kr` for Korean. The numerals always stay Saira.
- `unchanged.json` lists what may stay as it is in every language: units and names.

## A new phrase or a new app

Write the phrase in English in the app and add it to every language here. Nothing else is needed: the words that Python draws
go through `label`, `word`, `spread`, `write` and `caption` in `platform/sport-page/panel`, and those that iDrive draws through
`platform/idrive/words.hpp`.

## A new language

Add a file with a two-letter name and build the packs:

```
python tools/build/language_packs.py --language pl
```

The build lists the drawn phrases without a translation, words that do not fit and captions that touch another text or
a number. It fails until the list is empty. Classic pages need a look in iDrive, because their text is drawn in the car's
own font.

## What gets installed

`build/payload/<app>/languages/<language>/` has only what differs from the English app: the images with words, the menu texts
and the file `language` with the phrases of the page. The Apps Manager puts them together before it copies anything.
`manager/src/nbt/language-pack.js` does that and also finds out whether an installed app is up to date.

## Fonts

Sofia Sans Condensed is in `platform/sport-page/panel/fonts`. The three Noto fonts are large, so they are not in the repository.
Put them into `local/fonts` from [Google Fonts](https://github.com/google/fonts). `sha256sum -c platform/languages/fonts.sha256`
checks them:

| File | Source |
|---|---|
| `NotoSansSC.ttf` | `ofl/notosanssc/NotoSansSC[wght].ttf` |
| `NotoSansJP.ttf` | `ofl/notosansjp/NotoSansJP[wght].ttf` |
| `NotoSansKR.ttf` | `ofl/notosanskr/NotoSansKR[wght].ttf` |

All four have the SIL Open Font License 1.1.
