# Learning: Data Assets vs DataTables

Used by: [Encounters & Formations](../systems/Encounters_and_Formations.md). Decision: [0003](../decisions/0003-enemy-formation-encounter-split.md).

## The concept in plain words
Both put game content in **data the editor can author**, instead of in code.

| | **Data Asset** (`UDataAsset` / `UPrimaryDataAsset`) | **DataTable** (`UDataTable`) |
| --- | --- | --- |
| Shape | One typed object per asset file | Many rows of one struct in a single asset |
| Analogy | A JSON document with a schema (a C++ class) | A spreadsheet / CSV table |
| References | Other assets point at it directly (`TObjectPtr<USGEnemyDefinition>`) | You reference a table **plus a row name** (`FDataTableRowHandle`) |
| Editing | Full Details panel per asset, nested structs and arrays, conditions | Grid editor, CSV/JSON import and export |
| Logic | Can have C++ functions (`Describe()`, `ApplyToMesh()`) and validation (`IsDataValid`) | Rows are plain structs |
| Primary variant | `UPrimaryDataAsset` can be found and loaded by the Asset Manager by type/ID | n/a |

## How this project uses it
- `USGEnemyDefinition` and `USGBattleFormation` are **Primary Data Assets**. A formation *points at* enemy definitions, and an encounter *points at* a formation and a definition. Each is its own file, reusable anywhere.
- `USGBattleFormation::IsDataValid` catches authoring mistakes on save.
- **Planned DataTables:** per-level stat curves and XP tables (M2/M6), which are long, flat, spreadsheet-shaped data a designer may edit in Excel.

## Why Data Assets here
- Enemies and formations are **referenced by other content** (encounters, later loot tables and bosses). Direct asset references are type-safe and survive renames. Row-name strings don't.
- They carry **behaviour** (apply a mesh, describe themselves, validate).
- They have nested content (arrays of slots, an optional boss), which the Details panel edits more comfortably than a grid.

## Alternatives a UE developer would weigh
- **DataTable rows** for enemies: wins when you have hundreds of near-identical entries and want CSV round-tripping.
- **Blueprint classes as data** (a `BP_Enemy_Siege` per type, with defaults): wins when each type also needs *unique logic*. Heavier, and couples data to actor classes.
- **Curve Tables:** for numbers that vary by level (damage at level N). Complements either choice.
- **Hard-coded C++ structs:** never for content, since designers can't touch them.

## Questions to ask next time
1. Will other assets *reference* this content? → Data Asset.
2. Is it a long, uniform list someone will edit in a spreadsheet? → DataTable.
3. Does each entry need its own logic? → Blueprint class (or a Data Asset with an instanced object).
4. Does the content vary by level/tier? → add a Curve Table.

## Pitfalls and debugging
- **Hard references load everything they point to.** A formation loads its enemy meshes when it loads. That's fine for a slice. Large games switch to `TSoftObjectPtr` and async loading.
- **Validation only runs on save or explicit Validate.** Run **Tools → Validate Data** before builds.
- **Changing a C++ struct** (adding fields) is safe. **Renaming** fields loses existing data unless you add redirects.
