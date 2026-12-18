/* =========================================================================================

   This is an auto-generated file: Any edits you make may be overwritten!

*/

#pragma once

namespace BinaryData
{
    extern const char*   mask_png;
    const int            mask_pngSize = 5545265;

    extern const char*   eye_png;
    const int            eye_pngSize = 251765;

    extern const char*   MontserratMedium_ttf;
    const int            MontserratMedium_ttfSize = 198104;

    extern const char*   standardbookwebfont_ttf;
    const int            standardbookwebfont_ttfSize = 45280;

    extern const char*   standardboldwebfont_ttf;
    const int            standardboldwebfont_ttfSize = 43852;

    extern const char*   DELETE_svg;
    const int            DELETE_svgSize = 1854;

    extern const char*   Clear_svg;
    const int            Clear_svgSize = 1558;

    extern const char*   SAVEAS_svg;
    const int            SAVEAS_svgSize = 3410;

    extern const char*   TAPE_svg;
    const int            TAPE_svgSize = 2148;

    extern const char*   SYNC_svg;
    const int            SYNC_svgSize = 647;

    extern const char*   freeze_svg;
    const int            freeze_svgSize = 1426;

    extern const char*   SCAN_svg;
    const int            SCAN_svgSize = 1040;

    extern const char*   TransportLock_svg;
    const int            TransportLock_svgSize = 855;

    extern const char*   LIMIT_svg;
    const int            LIMIT_svgSize = 2707;

    extern const char*   FinishedFixedTakeROTATESOARROWPOINTSRIGHT_svg;
    const int            FinishedFixedTakeROTATESOARROWPOINTSRIGHT_svgSize = 767;

    // Number of elements in the namedResourceList and originalFileNames arrays.
    const int namedResourceListSize = 15;

    // Points to the start of a list of resource names.
    extern const char* namedResourceList[];

    // Points to the start of a list of resource filenames.
    extern const char* originalFilenames[];

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding data and its size (or a null pointer if the name isn't found).
    const char* getNamedResource (const char* resourceNameUTF8, int& dataSizeInBytes);

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding original, non-mangled filename (or a null pointer if the name isn't found).
    const char* getNamedResourceOriginalFilename (const char* resourceNameUTF8);
}
