# Run once in FreeType's downloaded sources (cmake/FreeType.cmake): letters are fitted to the
# pixels with Windows' roundings, found by comparing every letter (platform_fonts_check.exe,
# 2026-12-25). Without them some letters get a pixel more, less or elsewhere.

function(change file before after)
    file(READ ${file} text)
    string(FIND "${text}" "${after}" done)
    string(FIND "${text}" "${before}" at)
    if(NOT done EQUAL -1)
        return()
    endif()
    if(at EQUAL -1)
        message(FATAL_ERROR "FreeType's ${file} is not the one this was made for")
    endif()
    string(REPLACE "${before}" "${after}" text "${text}")
    file(WRITE ${file} "${text}")
endfunction()

# Products of 16.16 numbers: halves up, also below zero.
change(include/freetype/internal/ftcalc.h
    "ab = ADD_INT64( ab, 0x8000 + ( ab >> 63 ) )"
    "ab = ADD_INT64( ab, 0x8000 ) /* s3re */")
# A distance along a direction: its two products are rounded one by one.
change(src/truetype/ttinterp.c
    "return (FT_F26Dot6)( c >> 14 )"
    "(void)c;
    return (FT_F26Dot6)( ( ( MUL_INT64( ax, bx ) + 0x2000 ) >> 14 ) +
                         ( ( MUL_INT64( ay, by ) + 0x2000 ) >> 14 ) ) /* s3re */")
