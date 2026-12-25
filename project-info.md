# Project Info

## index

+--------------------+--------------------------------------------------------------+
| alias              | symbol                                                       |
+====================+==============================================================+
| @char              | const char* const                                            |
| @module-path       | ${CMAKE_CURRENT_SOURCE_DIR}/../jam                           |
| @source            | ${CMAKE_CURRENT_SOURCE_DIR}/Source                           |
| @generated         | ${CMAKE_CURRENT_SOURCE_DIR}/Source/generated                 |
| @display-book      | ${CMAKE_CURRENT_SOURCE_DIR}/Source/fonts/DisplayBook.ttf     |
| @display-bold      | ${CMAKE_CURRENT_SOURCE_DIR}/Source/fonts/DisplayBold.ttf     |
| @display-mono-book | ${CMAKE_CURRENT_SOURCE_DIR}/Source/fonts/DisplayMonoBook.ttf |
+--------------------+--------------------------------------------------------------+

## root

+------+--------------+--------------------+
| name | value        | description        |
+======+==============+====================+
| jam  | @module-path | JAM framework root |
+------+--------------+--------------------+

## project info

```
@brief Project metadata — the ProjectInfo namespace, generated.

Every field is a complete literal; nothing downstream derives, concatenates, or restates a value.
```

+------------------+-------+--------------------------------------------------+-----------+--------------------------------+
| name             | type  | value                                            | format    | description                    |
+==================+=======+==================================================+===========+================================+
| projectName      | @char | stamp                                            | toLiteral | Product name.                  |
| companyName      | @char | JRENG                                            | toLiteral | Company name.                  |
| legalCompanyName | @char | Jubilant Research of Eclectic Novelty Generation | toLiteral | Full legal company name.       |
| versionString    | @char | 0.0.1                                            | toLiteral | Product version string.        |
| versionNumber    | int   | 0x1                                              |           | Product version, hex encoding. |
| productWebsite   | @char | `https://jrengmusic.com`                         |           | Product website URL.           |
| companyEmail     | @char | info@jrengmusic.com                              | toLiteral | Company contact email.         |
+------------------+-------+--------------------------------------------------+-----------+--------------------------------+

## page

```
@brief Page sizes — the CSS size keywords a4 and letter, in points.

Each row is a CSS size keyword. The key indexes the width and height lookups.
```

+--------+-----+---------+--------+-------------+
| name   | key | width   | height | description |
+========+=====+=========+========+=============+
| a4     | 0   | 595.276 | 841.89 | ISO A4      |
| letter | 1   | 612     | 792    | US Letter   |
+--------+-----+---------+--------+-------------+

## page type

```
@brief Page types — the CSS named page types that stamp assigns.

Each row is a page type that selects a named page rule. The key is the enum value and the value is the CSS name.
```

+-----------+-----+--------------+-------------------------+
| name      | key | value        | description             |
+===========+=====+==============+=========================+
| cover     | 0   | `cover`      | Cover page              |
| toc       | 1   | `toc`        | Table-of-contents pages |
| index     | 2   | `index`      | Index pages             |
| backCover | 3   | `back-cover` | Back cover page         |
+-----------+-----+--------------+-------------------------+

## margin box

```
@brief Margin boxes — the alignment and the edge of each page-margin box.

Each row is a page-margin box keyed by its map::MarginBoxType value. The justification is the horizontal alignment of css-page-3 Table 2 with the vertical alignment in the middle. The bottom column is true for a box in the bottom margin.
```

+--------------+-----+----------------------------------+--------+---------------------------------+
| name         | key | justification                    | bottom | description                     |
+==============+=====+==================================+========+=================================+
| topLeft      | 0   | jam::Justification::centredLeft  | false  | Top left box, left aligned      |
| topCenter    | 1   | jam::Justification::centred      | false  | Top centre box, centred         |
| topRight     | 2   | jam::Justification::centredRight | false  | Top right box, right aligned    |
| bottomLeft   | 3   | jam::Justification::centredLeft  | true   | Bottom left box, left aligned   |
| bottomCenter | 4   | jam::Justification::centred      | true   | Bottom centre box, centred      |
| bottomRight  | 5   | jam::Justification::centredRight | true   | Bottom right box, right aligned |
+--------------+-----+----------------------------------+--------+---------------------------------+

## files

```
@brief Resource file names — the files namespace, generated.

Every field is the literal file name of an embedded resource.
```

+------------------+-------+------------+-----------+-----------------------------------------+
| name             | type  | value      | format    | description                             |
+==================+=======+============+===========+=========================================+
| help             | @char | HELP.md    | toLiteral | Help document                           |
| pageStyleSheet   | @char | page.css   | toLiteral | Page stylesheet, the user-agent default |
| manualStyleSheet | @char | manual.css | toLiteral | Manual stylesheet                       |
+------------------+-------+------------+-----------+-----------------------------------------+

## cmake

+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| key                         | value                                                                | description                         |
+=============================+======================================================================+=====================================+
| description                 | Simply Turns Any Markdown into PDF                                   | Project description, single line    |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| minimumVersion              | 3.25                                                                 | CMake minimum version               |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| cxxStandard                 | 17                                                                   | C++ language standard               |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| deploymentTarget            | `11.0`                                                               | Minimum macOS deployment target     |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| msvcRuntime                 | `MultiThreaded$<$<CONFIG:Debug>:Debug>`                              | MSVC runtime library selection      |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| compileJobMemory            | 1280                                                                 | Compile pool RAM per job, MiB       |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| modulePath                  | @module-path                                                         | Module root                         |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| installDirectory            | $<IF:$<PLATFORM_ID:Windows>,$ENV{USERPROFILE},$ENV{HOME}>/.local/bin | Installed binary directory          |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| bundleIdentifier            | com.jrengmusic.stamp                                                 | Bundle identifier                   |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| targetName                  | stamp                                                                | CMake target name                   |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| productName                 | stamp                                                                | Product name                        |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| buildVersion                | 0.0.1                                                                | Build version string                |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| interproceduralOptimization | ON                                                                   | CMAKE_INTERPROCEDURAL_OPTIMIZATION  |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| repository                  | jrengmusic/stamp                                                     | GitHub repository of the release    |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| installerResourceDirectory  | ${CMAKE_SOURCE_DIR}/cast/installer/resources                         | Installer artwork directory         |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+
| installDirectoryWindows     | $PROFILE\\.local\\bin                                                | Windows installer default directory |
+-----------------------------+----------------------------------------------------------------------+-------------------------------------+

## architecture

+--------+
| value  |
+========+
| x86_64 |
| arm64  |
+--------+

## modules

+--------------+-----------------------+-----------------------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------+
| root         | name                  | dependencies                                                                                              | description                                                                                      |
+==============+=======================+===========================================================================================================+==================================================================================================+
| @module-path | jam_core              | Threads::Threads                                                                                          | JAM Core                                                                                         |
| @module-path | jam_events            | jam_core                                                                                                  | Clean-room MessageManager, Timer, MessageUpdater, ChangeBroadcaster, and IPC                     |
| @module-path | jam_data_structures   | jam_core jam_events                                                                                       | Properties tree, lock-free Parameters, and the Model over both                                   |
| @module-path | jam_document          | jam_core                                                                                                  | Universal line break and reflow (UAX #14)                                                        |
| @module-path | jam_web               | jam_core                                                                                                  | HTML authored-subset and CSS Syntax Level 3 subset tokenizers and parsers                        |
| @module-path | jam_style             | jam_core                                                                                                  | JAM Style — colour, font, icon and metric ids                                                    |
| @module-path | jam_markdown          | jam_core jam_document jam_web                                                                             | Clean-room native CommonMark + GFM markdown parsing and rendering                                |
| @module-path | jam_mermaid_diagram   | jam_core jam_document jam_web                                                                             | Clean-room native mermaid diagram parsing over jam::Document producing the semantic Element tree |
| @module-path | jam_graphics          | jam_core jam_data_structures jam_events jam_style                                                         | Graphics utilities, blur, shadows, colours, fonts, mesh                                          |
| @module-path | jam_pdf               | jam_core jam_data_structures jam_graphics                                                                 | Clean-room PDF document model, writer and graphics context                                       |
| @module-path | jam_gui_basics        | jam_core jam_events jam_graphics jam_data_structures jam_style jam_document                               | GUI foundation — Component, Window, widgets and style                                            |
| @module-path | jam_terminal          | jam_core jam_events jam_data_structures                                                                   | VT read-side engine, TTY, protocol vocabulary, keyboard encoding                                 |
| @module-path | jam_markdown_graphics | jam_core jam_document jam_graphics jam_gui_basics jam_markdown jam_mermaid_diagram jam_style jam_terminal | Markdown and mermaid materialisation, layout and view component                                  |
| @module-path | jam_tui               | jam_core jam_events jam_graphics jam_style jam_markdown jam_markdown_graphics jam_gui_basics jam_terminal | Terminal user interface components, painted through the terminal graphics context                |
+--------------+-----------------------+-----------------------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------+

## source glob

+---------+-----------+-------------------------------------+
| path    | extension | description                         |
+=========+===========+=====================================+
| @source | cpp       | Source .cpp files                   |
| @source | h         | Source headers, including generated |
+---------+-----------+-------------------------------------+

## macro

+------------------+---------------------------------------------------+-------------------------------------------------+
| name             | value                                             | description                                     |
+==================+===================================================+=================================================+
| win32LeanAndMean | `$<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN=1>` | Exclude rarely used Windows headers             |
| nominmax         | `$<$<PLATFORM_ID:Windows>:NOMINMAX=1>`            | No Windows min/max macros                       |
| win32Ie          | `$<$<PLATFORM_ID:Windows>:_WIN32_IE=0x0A00>`      | Windows IE platform version                     |
| haveFreetype     | HAVE_FREETYPE                                     | FreeType font backend, consumed by jam_graphics |
| haveUnistdH      | `$<$<NOT:$<PLATFORM_ID:Windows>>:HAVE_UNISTD_H>`  | POSIX unistd.h present, non-Windows             |
| debugConfig      | `$<$<CONFIG:Debug>:DEBUG=1;_DEBUG=1>`             | Enable JAM_DEBUG in Debug builds                |
| releaseConfig    | `$<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>`              | Disable assertions in Release builds            |
+------------------+---------------------------------------------------+-------------------------------------------------+

## include

+------------+--------------+--------------------------------------+
| name       | value        | description                          |
+============+==============+======================================+
| modulePath | @module-path | Module root, for #include resolution |
| generated  | @generated   | Generated headers                    |
+------------+--------------+--------------------------------------+

## binary

+------------------+----------------------------------------------------------+----------------------------------------------+
| name             | value                                                    | description                                  |
+==================+==========================================================+==============================================+
| help             | Source/HELP.md                                           | Help document source                         |
| pageStyleSheet   | Source/page.css                                          | Page stylesheet, embedded as BinaryData      |
| manualStyleSheet | Source/manual.css                                        | Manual stylesheet, embedded as BinaryData    |
| styleSheet       | ../jam/jam_tui/page/style.css                            | Stylesheet, embedded as BinaryData           |
| displayBook      | @display-book                                            | Markdown body font, embedded as BinaryData   |
| displayBold      | @display-bold                                            | Markdown bold font, embedded as BinaryData   |
| displayMonoBook  | @display-mono-book                                       | Markdown mono font, embedded as BinaryData   |
| jamSvg           | `${CMAKE_CURRENT_SOURCE_DIR}/../jam/resources/svg/*.svg` | Shared JAM SVG icons, embedded as BinaryData |
+------------------+----------------------------------------------------------+----------------------------------------------+

## app binary

+--------+----------------------+------------------------------------+
| name   | value                | description                        |
+========+======================+====================================+
| binary | ${CAST_BINARY_FILES} | Application BinaryData input files |
+--------+----------------------+------------------------------------+

## toolchain

+----------+---------+----------------------------------------------------------------------------+
| argument | command | flag                                                                       |
+==========+=========+============================================================================+
|          | cast    | ../jam/cast/spell.md                                                       |
+----------+---------+----------------------------------------------------------------------------+
|          | cmake   | -S . -B Builds/Release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCAST_SIGN=ON  |
+----------+---------+----------------------------------------------------------------------------+
|          | ninja   | -C Builds/Release                                                          |
+----------+---------+----------------------------------------------------------------------------+
|          | cmake   | -P gh.cmake                                                                |
+----------+---------+----------------------------------------------------------------------------+
| debug    | cast    | ../jam/cast/spell.md                                                       |
+----------+---------+----------------------------------------------------------------------------+
| debug    | cmake   | -S . -B Builds/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug                     |
+----------+---------+----------------------------------------------------------------------------+
| debug    | ninja   | -C Builds/Debug                                                            |
+----------+---------+----------------------------------------------------------------------------+
| no-sign  | cast    | ../jam/cast/spell.md                                                       |
+----------+---------+----------------------------------------------------------------------------+
| no-sign  | cmake   | -S . -B Builds/Release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCAST_SIGN=OFF |
+----------+---------+----------------------------------------------------------------------------+
| no-sign  | ninja   | -C Builds/Release                                                          |
+----------+---------+----------------------------------------------------------------------------+

## pack

+----------+------------+------------+-----------------------------------+
| name     | mac        | win        | description                       |
+==========+============+============+===================================+
| folder   | ../Release | ../Release | Archive folder                    |
| format   | pkg        | exe        | Archive format                    |
| platform | macOS      | Windows    | Platform word in the archive name |
+----------+------------+------------+-----------------------------------+

## release notes

+-----------------------------------------------------------------------------------------------------------------+
| note                                                                                                            |
+=================================================================================================================+
| Release lane: a signed macOS pkg and Windows x64 and arm64 installers, uploaded to the GitHub release.          |
| stamp input.md output.pdf turns markdown into PDF with real text, fixed A4 or Letter pages, and embedded fonts. |
| Signing data lives in cast/signing.md, and entitlements.plist is generated from it.                             |
+-----------------------------------------------------------------------------------------------------------------+

## release

+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| name                    | mac                            | win            | clangCl                        | stage  | description                                                                           |
+=========================+================================+================+================================+========+=======================================================================================+
| shadow                  | -Wno-shadow                    | /wd4456        | -Wno-shadow                    |        | Lambda captures / declarations may shadow intentionally                               |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| unusedParameter         | -Wno-unused-parameter          | /wd4100        | -Wno-unused-parameter          |        | Debug/template code may not use all parameters                                        |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| floatEqual              | -Wno-float-equal               |                | -Wno-float-equal               |        | Exact float comparisons                                                               |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| signConversion          | -Wno-sign-conversion           |                | -Wno-sign-conversion           |        | Array indexing, safe in this context                                                  |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| switchEnum              | -Wno-switch-enum               |                | -Wno-switch-enum               |        | Not every enum needs every case handled                                               |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| floatToDoubleConversion | -Wno-implicit-float-conversion | /wd4244        | -Wno-implicit-float-conversion |        | double/float conversions                                                              |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| macroRedefined          | -Wno-macro-redefined           | /wd4005        | -Wno-macro-redefined           |        | Macro redefinition                                                                    |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| permissiveMinus         |                                | /permissive-   |                                |        | Standards conformance matching clang — Function::Map identity-cast deduction needs it |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| rvalueCast              |                                | /Zc:rvalueCast |                                |        | Off by default, not implied by /permissive- — needed for correct T deduction          |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| warningLevel4           |                                | /W4            |                                |        | Warning level 4                                                                       |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| fullPathInPdb           |                                | /FC            |                                |        | Full path in PDB, required for debugger source-line resolution                        |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| optimization            | -O3                            | /O2            | /clang:-O3                     |        | Full optimization                                                                     |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| linkTimeOptimization    | -flto                          | /GL            | -flto                          |        | Link-time optimization codegen                                                        |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| linkTimeCodegen         |                                | /LTCG          |                                | linker | MSVC whole-program link-time codegen                                                  |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| deadCodeStripping       | -dead_strip                    | /OPT:REF       |                                | linker | Strip unreferenced functions and data                                                 |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| deadDylibStripping      | -Wl,-dead_strip_dylibs         |                |                                | linker | Drop the libraries that no live code references.                                      |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| exportedSymbols         | -Wl,-exported_symbol,_main     |                |                                | linker | Export the entry point only.                                                          |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+
| identicalCodeFolding    |                                | /OPT:ICF       |                                | linker | Fold identical COMDATs                                                                |
+-------------------------+--------------------------------+----------------+--------------------------------+--------+---------------------------------------------------------------------------------------+

## debug

+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| name                    | mac                            | win            | clangCl                        | stage | description                                                                           |
+=========================+================================+================+================================+=======+=======================================================================================+
| shadow                  | -Wno-shadow                    | /wd4456        | -Wno-shadow                    |       | Lambda captures / declarations may shadow intentionally                               |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| unusedParameter         | -Wno-unused-parameter          | /wd4100        | -Wno-unused-parameter          |       | Debug/template code may not use all parameters                                        |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| floatEqual              | -Wno-float-equal               |                | -Wno-float-equal               |       | Exact float comparisons                                                               |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| signConversion          | -Wno-sign-conversion           |                | -Wno-sign-conversion           |       | Array indexing, safe in this context                                                  |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| switchEnum              | -Wno-switch-enum               |                | -Wno-switch-enum               |       | Not every enum needs every case handled                                               |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| floatToDoubleConversion | -Wno-implicit-float-conversion | /wd4244        | -Wno-implicit-float-conversion |       | double/float conversions                                                              |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| macroRedefined          | -Wno-macro-redefined           | /wd4005        | -Wno-macro-redefined           |       | Macro redefinition                                                                    |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| permissiveMinus         |                                | /permissive-   |                                |       | Standards conformance matching clang — Function::Map identity-cast deduction needs it |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| rvalueCast              |                                | /Zc:rvalueCast |                                |       | Off by default, not implied by /permissive- — needed for correct T deduction          |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| warningLevel4           |                                | /W4            |                                |       | Warning level 4                                                                       |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| fullPathInPdb           |                                | /FC            |                                |       | Full path in PDB, required for debugger source-line resolution                        |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| optimization            | -O0                            | /Od            |                                |       | No optimization                                                                       |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
| debugSymbols            | -g                             | /Zi            | /Z7                            |       | Debug symbols                                                                         |
+-------------------------+--------------------------------+----------------+--------------------------------+-------+---------------------------------------------------------------------------------------+
