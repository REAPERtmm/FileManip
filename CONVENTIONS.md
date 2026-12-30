# Conventions FileManip

Périmètre vérifié par la CI : `main.cpp` et tout `src/`. Le reste (resources, .idea, cmake-build*) est ignoré.
Une ligne contenant `// NOLINT` (ou suivant `// NOLINTNEXTLINE`) échappe aux contrôles.

## Fichiers et dossiers

| Élément                        | Règle                                                             |
|--------------------------------|-------------------------------------------------------------------|
| Fichiers et dossiers de `src/` | `snake_case`, mots séparés (`file_stream.h`) ; extensions libres  |
| Headers                        | `include/<dossier>/x.h`, sources en miroir dans `src/<dossier>/`  |
| Garde                          | `#pragma once` en première ligne de code                          |
| Includes                       | `#include <dossier/x.h>` partout, jamais de guillemets ni de `..` |

| Dossier        | Contenu                                                          |
|----------------|------------------------------------------------------------------|
| `file/stream/` | Accès au fichier : `BaseFile`, `FileStream`, `FileBuffer`        |
| `file/data/`   | `FileData` et les interfaces, un fichier par interface           |
| `image/`       | `ImageData` (un dossier par type de fichier)                     |
| `image/<fmt>/` | Un sous-dossier par format (`bmp`, `png`, `jpeg`)                |
| `compression/` | `huffman/`, `deflate/`, `zlib/` : une couche par dossier          |
| `helper/`      | Outils génériques (bits, checksum, couleurs, texte)              |

Dans `<type>/<format>/` : `file_x.h` (le `FileData`), `header_x.h` (en-tête du fichier), `meta_x.h` (informations sans
effet sur le contenu), puis un fichier par autre famille de structs ou étape de décodage (`chunk_png.h`, `decoder_bmp.h`).

## Identifiants

| Élément                                                     | Règle                                           | Exemple                            |
|-------------------------------------------------------------|-------------------------------------------------|------------------------------------|
| Namespace                                                   | `lower_case`, unique                            | `fm`                               |
| class, struct, union, alias                                 | `PascalCase` ; au plus un suffixe `_ACRONYME`   | `FileData_BMP`, `ChunkExtractFunc` |
| Interface (classe abstraite sans donnée)                    | préfixe `I` + `PascalCase`                      | `IImageFile`                       |
| enum                                                        | préfixe `E` + `PascalCase` (+ suffixe)          | `EChunkType_PNG`                   |
| Valeurs d'enum                                              | `UPPER_SNAKE`                                   | `TRNS`, `GRAY_ALPHA`               |
| Paramètres de template                                      | `PascalCase`                                    | `T`, `Header`                      |
| Fonctions, méthodes (même privées ou statiques)             | `PascalCase`, aucun préfixe                     | `DecodeBlockZLIB`, `GetWidth`      |
| Variables locales, paramètres                               | `snake_case`                                    | `data_size`, `i`                   |
| Membres publics                                             | `camelBack` ; pointeur : `p` + PascalCase       | `bitsPerPixel`, `pBuffer`          |
| Membres privés ou protégés                                  | `m_` + camelBack ; pointeur : `mp_` + camelBack | `m_header`, `mp_file`              |
| Membres statiques non const                                 | `PascalCase`, sans `m_`                         | `Counter`                          |
| Constantes (globales, membres, `constexpr`, `static const`) | `UPPER_SNAKE`                                   | `MAX_SIZE`                         |
| Variables globales ou de fichier                            | `UPPER_SNAKE`                                   | `GLOBAL_STATE`                     |
| Macros                                                      | libre                                           |                                    |

Priorité : **const > static > pointeur > private**. Un `const` local ou un paramètre `const` reste en `snake_case` ;
seul un `constexpr` local passe en `UPPER_SNAKE`. Aucun préfixe de pointeur sur les variables locales et paramètres.
Les variables d'une lettre en minuscule sont valides (`i`, `x`, `r`, `g`, `b`, `a`).

## Acronymes

- Liste dans `tools/acronyms.txt` (formats, couleurs, noms de chunks PNG, marqueurs JPEG...).
- Toujours en MAJUSCULES dans les types, fonctions et valeurs d'enum (`PNG`, `TRNS`). Dans une variable `camelBack`, en
  tête, en minuscules (`m_ihdr`).
- Dans un **type**, un acronyme final devient un suffixe `_ACRONYME` ; un acronyme en début de nom passe en suffixe ; un
  acronyme au milieu reste collé (`FileCOREHeader_BMP`) ; un seul underscore par type ; le suffixe doit figurer dans la
  liste.
- Cette règle ne s'applique qu'aux types : fonctions et variables gardent l'acronyme collé (`DecompressZLIB`).

## Vocabulaire

Identifiants en anglais. Mots interdits (liste dans `check_conventions.py`) : `bloc` → `block`, `Endianess` →
`Endianness`. Commentaires `TODO:` (deux-points collés).

## Mise en page (`.clang-format`)

4 espaces, accolades à la ligne (Allman), contenu des namespaces indenté, `T* p`, `const T`, pas de limite de colonne,
saut de ligne final.

## Autres

`auto` autorisé (rien d'imposé) ; `new`/`delete` bruts non contrôlés ; `[[nodiscard]]`, `override`, `noexcept` non
imposés.
