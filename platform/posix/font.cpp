// SPDX-License-Identifier: BSD-3-Clause
// Copyright (C) 2024-2026 Alibek Omarov

#include "platform/common/font.h"

#include <stdio.h>
#include <string.h>

#if defined( FREEVGUI_USE_FREETYPE )
#include <ft2build.h>
#include FT_FREETYPE_H

namespace
{
static FT_Library s_ftLibrary = nullptr;
static bool s_ftInitAttempted = false;
static bool s_ftInitialized = false;

static bool EnsureFreeType()
{
	if( !s_ftInitAttempted )
	{
		s_ftInitAttempted = true;
		s_ftInitialized = FT_Init_FreeType( &s_ftLibrary ) == 0;
	}

	return s_ftInitialized;
}

static bool FontFileExists( const char *path )
{
	if( !path || !*path )
		return false;

	FILE *file = fopen( path, "rb" );

	if( !file )
		return false;

	fclose( file );
	return true;
}

static const char *FindFontFile( const char *name, int weight, bool italic )
{
	if( name && strchr( name, '/' ) && FontFileExists( name ))
		return name;

	const bool monospace = name && (
		strstr( name, "Fixed" ) ||
		strstr( name, "Mono" ) ||
		strstr( name, "Courier" ));

	static const char *const sansRegular[] =
	{
		"/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
		"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
		"/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
		"/usr/share/fonts/truetype/freefont/FreeSans.ttf",
		"/System/Library/Fonts/Supplemental/Arial.ttf",
		nullptr
	};
	static const char *const sansBold[] =
	{
		"/usr/share/fonts/truetype/liberation2/LiberationSans-Bold.ttf",
		"/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
		"/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
		"/usr/share/fonts/truetype/freefont/FreeSansBold.ttf",
		"/System/Library/Fonts/Supplemental/Arial Bold.ttf",
		nullptr
	};
	static const char *const sansItalic[] =
	{
		"/usr/share/fonts/truetype/liberation2/LiberationSans-Italic.ttf",
		"/usr/share/fonts/truetype/dejavu/DejaVuSans-Oblique.ttf",
		"/usr/share/fonts/truetype/liberation/LiberationSans-Italic.ttf",
		"/usr/share/fonts/truetype/freefont/FreeSansOblique.ttf",
		"/System/Library/Fonts/Supplemental/Arial Italic.ttf",
		nullptr
	};
	static const char *const sansBoldItalic[] =
	{
		"/usr/share/fonts/truetype/liberation2/LiberationSans-BoldItalic.ttf",
		"/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf",
		"/usr/share/fonts/truetype/liberation/LiberationSans-BoldItalic.ttf",
		"/usr/share/fonts/truetype/freefont/FreeSansBoldOblique.ttf",
		"/System/Library/Fonts/Supplemental/Arial Bold Italic.ttf",
		nullptr
	};
	static const char *const monoRegular[] =
	{
		"/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
		"/usr/share/fonts/truetype/liberation2/LiberationMono-Regular.ttf",
		"/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
		"/usr/share/fonts/truetype/freefont/FreeMono.ttf",
		nullptr
	};
	static const char *const monoBold[] =
	{
		"/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
		"/usr/share/fonts/truetype/liberation2/LiberationMono-Bold.ttf",
		"/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf",
		"/usr/share/fonts/truetype/freefont/FreeMonoBold.ttf",
		nullptr
	};
	static const char *const monoItalic[] =
	{
		"/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Oblique.ttf",
		"/usr/share/fonts/truetype/liberation2/LiberationMono-Italic.ttf",
		"/usr/share/fonts/truetype/liberation/LiberationMono-Italic.ttf",
		"/usr/share/fonts/truetype/freefont/FreeMonoOblique.ttf",
		nullptr
	};
	static const char *const monoBoldItalic[] =
	{
		"/usr/share/fonts/truetype/dejavu/DejaVuSansMono-BoldOblique.ttf",
		"/usr/share/fonts/truetype/liberation2/LiberationMono-BoldItalic.ttf",
		"/usr/share/fonts/truetype/liberation/LiberationMono-BoldItalic.ttf",
		"/usr/share/fonts/truetype/freefont/FreeMonoBoldOblique.ttf",
		nullptr
	};

	const char *const *paths;

	if( monospace )
		paths = weight >= 600 ? ( italic ? monoBoldItalic : monoBold ) : ( italic ? monoItalic : monoRegular );
	else
		paths = weight >= 600 ? ( italic ? sansBoldItalic : sansBold ) : ( italic ? sansItalic : sansRegular );

	for( int i = 0; paths[i]; i++ )
	{
		if( FontFileExists( paths[i] ))
			return paths[i];
	}

	return nullptr;
}

class FontPlat_FreeType : public vgui::BaseFontPlat
{
public:
	FontPlat_FreeType( const char *newName, int newTall, int newWide, float newRotation, int newWeight,
		bool newItalic, bool newUnderline, bool newStrikeout, bool newSymbol ) :
		name( newName ),
		tall( newTall > 0 ? newTall : 16 ),
		wide( newWide ),
		rotation( newRotation ),
		weight( newWeight ),
		italic( newItalic ),
		underline( newUnderline ),
		strikeout( newStrikeout ),
		symbol( newSymbol ),
		face( nullptr ),
		lineTall( tall )
	{
		if( !EnsureFreeType() )
			return;

		const char *path = FindFontFile( name, weight, italic );

		if( !path || FT_New_Face( s_ftLibrary, path, 0, &face ) != 0 )
			return;

		if( FT_Set_Pixel_Sizes( face, wide > 0 ? wide : 0, tall ) != 0 )
		{
			FT_Done_Face( face );
			face = nullptr;
			return;
		}

		if( face->size )
		{
			int metricsHeight = (int)( face->size->metrics.height >> 6 );

			if( metricsHeight > lineTall )
				lineTall = metricsHeight;
		}
	}

	virtual ~FontPlat_FreeType() override
	{
		if( face )
			FT_Done_Face( face );
	}

	bool isValid() const
	{
		return face != nullptr;
	}

	virtual bool equals( const char *newName, int newTall, int newWide, float newRotation, int newWeight,
		bool newItalic, bool newUnderline, bool newStrikeout, bool newSymbol ) override
	{
		return name && newName && strcmp( name, newName ) == 0 &&
			tall == ( newTall > 0 ? newTall : 16 ) && wide == newWide &&
			rotation == newRotation && weight == newWeight && italic == newItalic &&
			underline == newUnderline && strikeout == newStrikeout && symbol == newSymbol;
	}

	virtual void getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, unsigned char *rgba ) override
	{
		if( !face || !rgba || FT_Load_Char( face, (FT_ULong)ch, FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL ) != 0 )
			return;

		const FT_Bitmap &bitmap = face->glyph->bitmap;
		const int top = (int)( face->size->metrics.ascender >> 6 ) - face->glyph->bitmap_top;

		for( unsigned int y = 0; y < bitmap.rows; y++ )
		{
			const unsigned char *source = bitmap.pitch >= 0 ?
				bitmap.buffer + y * bitmap.pitch :
				bitmap.buffer + ( bitmap.rows - 1 - y ) * ( -bitmap.pitch );

			const int dstY = rgbaY + top + (int)y;

			if( dstY < 0 || dstY >= rgbaTall )
				continue;

			for( unsigned int x = 0; x < bitmap.width; x++ )
			{
				const int dstX = rgbaX + (int)x;

				if( dstX < 0 || dstX >= rgbaWide )
					continue;

				unsigned char alpha = 0;

				if( bitmap.pixel_mode == FT_PIXEL_MODE_GRAY )
				{
					alpha = source[x];

					if( bitmap.num_grays > 1 && bitmap.num_grays != 256 )
						alpha = (unsigned char)( alpha * 255 / ( bitmap.num_grays - 1 ));
				}
				else if( bitmap.pixel_mode == FT_PIXEL_MODE_MONO )
				{
					alpha = ( source[x >> 3] & ( 0x80 >> ( x & 7 ))) ? 255 : 0;
				}

				if( !alpha )
					continue;

				unsigned char *pixel = &rgba[( dstY * rgbaWide + dstX ) * 4];
				pixel[0] = pixel[1] = pixel[2] = 255;
				pixel[3] = alpha;
			}
		}
	}

	virtual void getCharABCwide( int ch, int &a, int &b, int &c ) override
	{
		a = b = c = 0;

		if( !face || FT_Load_Char( face, (FT_ULong)ch, FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL ) != 0 )
			return;

		a = face->glyph->bitmap_left;
		b = (int)face->glyph->bitmap.width;
		c = (int)( face->glyph->advance.x >> 6 ) - a - b;
	}

	virtual int getTall() override
	{
		return lineTall;
	}

	virtual int getWide() override
	{
		return wide;
	}

	virtual void drawSetTextFont( vgui::SurfacePlat * ) override
	{
	}

private:
	const char *name;
	int tall;
	int wide;
	float rotation;
	int weight;
	bool italic;
	bool underline;
	bool strikeout;
	bool symbol;
	FT_Face face;
	int lineTall;
};
}
#endif

using namespace vgui;

BaseFontPlat *vgui::FontPlat_CreateSystem( const char *name, int tall, int wide, float rotation, int weight,
	bool italic, bool underline, bool strikeout, bool symbol )
{
#if defined( FREEVGUI_USE_FREETYPE )
	FontPlat_FreeType *font = new FontPlat_FreeType( name, tall, wide, rotation, weight, italic, underline, strikeout, symbol );

	if( font->isValid() )
		return font;

	delete font;
#else
	(void)name;
	(void)tall;
	(void)wide;
	(void)rotation;
	(void)weight;
	(void)italic;
	(void)underline;
	(void)strikeout;
	(void)symbol;
#endif
	return nullptr;
}
