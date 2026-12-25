# Run on FreeType's downloaded sources (cmake/FreeType.cmake): letters are fitted to the pixels
# with Windows' arithmetic. Found by comparing the fitted outlines point by point
# (GetGlyphOutline, 54,000 letters of nine fonts from 9 to 40 pixels, 2026-12-25): with FreeType's
# own roundings 4,259 of them have a point elsewhere, mostly by 1/64 of a pixel, with these 40.
# Sometimes that decides about a pixel. May be run again: what is done already is left alone.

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

# Directions (unit vectors): exactly to the nearest, not nearly and towards zero.
change(src/truetype/ttinterp.c
[=[  static FT_Bool
  Normalize( FT_F26Dot6      Vx,]=]
[=[  /* s3re: 0x4000 * |part| / length of (part, other) */
  static FT_F2Dot14
  Unit_Part( FT_F26Dot6  part,
             FT_F26Dot6  other )
  {
    FT_UInt64  a      = (FT_UInt64)FT_ABS( part );
    FT_UInt64  b      = (FT_UInt64)FT_ABS( other );
    FT_UInt64  halves = 0;  /* the result's */
    FT_UInt64  bit;


    while ( a > 0x10000 || b > 0x10000 )
    {
      a >>= 1;
      b >>= 1;
    }
    for ( bit = 0x8000; bit != 0; bit >>= 1 )
      if ( ( halves + bit ) * ( halves + bit ) * ( a * a + b * b ) <= ( a * a ) << 30 )
        halves += bit;
    halves = ( halves + 1 ) >> 1;
    return (FT_F2Dot14)( part < 0 ? -(FT_Long)halves : (FT_Long)halves );
  }


  static FT_Bool
  Normalize( FT_F26Dot6      Vx,]=])
change(src/truetype/ttinterp.c
[=[    R->x = (FT_F2Dot14)( V.x / 4 );
    R->y = (FT_F2Dot14)( V.y / 4 );]=]
[=[    R->x = Unit_Part( Vx, Vy ); /* s3re */
    R->y = Unit_Part( Vy, Vx );]=])
change(src/truetype/ttinterp.c "    FT_Vector_NormLen( &V );" "    (void)V; /* s3re */")

# A move along a direction: in one division, not with a factor calculated before.
change(src/truetype/ttinterp.c
[=[  static void
  Direct_Move( TT_ExecContext  exc,]=]
[=[  /* s3re */
  static FT_F26Dot6
  Move_Part( TT_ExecContext  exc,
             FT_F26Dot6      distance,
             FT_F2Dot14      part )
  {
    FT_Long  F_dot_P =
             ( (FT_Long)exc->GS.projVector.x * exc->GS.freeVector.x +
               (FT_Long)exc->GS.projVector.y * exc->GS.freeVector.y +
               0x2000L ) >> 14;


    if ( F_dot_P >= 0x3FFEL )
      return (FT_F26Dot6)( ( MUL_INT64( distance, part ) + 0x2000 ) >> 14 );
    return FT_MulDiv( distance, part, F_dot_P );
  }


  static void
  Direct_Move( TT_ExecContext  exc,]=])
foreach(axis x y)
    change(src/truetype/ttinterp.c "v = exc->moveVector.${axis};"
        "v = exc->moveVector.${axis} != 0 ? exc->GS.freeVector.${axis} : 0; /* s3re */")
endforeach()
change(src/truetype/ttinterp.c "FT_MulFix( distance, v )" "Move_Part( exc, distance, v )")
# Which directions are too far from each other for a move.
change(src/truetype/ttinterp.c
    "else if ( -0x1555L < F_dot_P && F_dot_P < 0x1555L )"
    "else if ( -0x400L < F_dot_P && F_dot_P < 0x400L ) /* s3re */")

# MUL: halves up, also below zero.
change(src/truetype/ttinterp.c
    "args[0] = FT_MulDiv( args[0], args[1], 64L );"
    "args[0] = (FT_Long)( ( MUL_INT64( args[0], args[1] ) + 32 ) >> 6 ); /* s3re */")

# IUP, the points between two that were moved: each by its own division. A point level with
# both goes with the second.
change(src/truetype/ttinterp.c
[=[          x = ADD_LONG( cur1,
                        FT_MulFix( SUB_LONG( worker->orus[i].x, orus1 ),
                                   scale ) );]=]
[=[          (void)scale; /* s3re */
          x = ADD_LONG( cur1,
                        (FT_F26Dot6)( ( MUL_INT64( SUB_LONG( cur2, cur1 ),
                                                   SUB_LONG( worker->orus[i].x, orus1 ) ) +
                                        ( SUB_LONG( orus2, orus1 ) >> 1 ) ) /
                                      SUB_LONG( orus2, orus1 ) ) );]=])
change(src/truetype/ttinterp.c "if ( x <= org1 )" "if ( x <= org1 && x < org2 ) /* s3re */")

# ISECT, where two lines meet: Windows' order of the divisions.
change(src/truetype/ttinterp.c
[=[    discriminant = ADD_LONG( FT_MulDiv( dax, NEG_LONG( dby ), 0x40 ),]=]
[=[    /* s3re */
    {
      FT_F26Dot6  along, across;


      if ( dby == 0 )
      {
        along  = -dy;
        across = -day;
      }
      else if ( dbx == 0 )
      {
        along  = -dx;
        across = -dax;
      }
      else if ( FT_ABS( dbx ) < FT_ABS( dby ) )
      {
        along  = -dx - FT_MulDiv( -dy, dbx, dby );
        across = FT_MulDiv( day, dbx, dby ) - dax;
      }
      else
      {
        along  = -dy - FT_MulDiv( -dx, dby, dbx );
        across = FT_MulDiv( dax, dby, dbx ) - day;
      }

      if ( across != 0 )
      {
        exc->zp2.cur[point].x = exc->zp1.cur[a0].x + FT_MulDiv( dax, along, across );
        exc->zp2.cur[point].y = exc->zp1.cur[a0].y + FT_MulDiv( day, along, across );
        exc->zp2.tags[point] |= FT_CURVE_TAG_TOUCH_BOTH;
        return;
      }
    }

    discriminant = ADD_LONG( FT_MulDiv( dax, NEG_LONG( dby ), 0x40 ),]=])

# A letter whose origin is between two pixels is moved to the nearer one before it is fitted, not after.
change(src/truetype/ttgload.c
[=[    /* save original point positions in `org' array */
    if ( n_ins > 0 )]=]
[=[    /* s3re */
    {
      FT_Pos  origin = zone->cur[zone->n_points - 4].x;
      FT_Pos  shift  = FT_PIX_ROUND( origin ) - origin;
      FT_Int  n;


      for ( n = 0; shift != 0 && n < zone->n_points; n++ )
        zone->cur[n].x += shift;
    }

    /* save original point positions in `org' array */
    if ( n_ins > 0 )]=])
