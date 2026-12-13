// SPDX-License-Identifier: BSD-3-Clause
// Copyright (C) 2024-2026 Alibek Omarov

#include "support.h"
#include "controls/button.h"
#include "font.h"

#include <stdio.h>
#include <string.h>

using namespace vgui;

const vgui_support_api_t *vgui::g_engine = nullptr;
Panel *vgui::g_rootPanel = nullptr;
XashSurface *vgui::g_surface = nullptr;

static Panel *g_menuPanel = nullptr;
static Button *g_menuTitle = nullptr;
static Button *g_menuTitle2 = nullptr;
static Font *g_menuTitleFont = nullptr;

static char g_menuTitleText[64] = "";
static char g_menuTitleText2[64] = "";
static char g_menuTitleFontName[64] = "";
static int g_menuTitleFontSize = 0;
static int g_menuTitleFontWeight = 0;

// declare as global so it installs itself as App::getInstance singleton
static XashApp staticApp;

static void XashStartup( int width, int height )
{
	if( g_rootPanel )
	{
		g_rootPanel->setSize( width, height );

		if( g_menuPanel )
			g_menuPanel->setSize( width, height );

		return;
	}

	g_rootPanel = new Panel( 0, 0, width, height );
	g_rootPanel->setPaintBorderEnabled( false );
	g_rootPanel->setPaintBackgroundEnabled( false );
	g_rootPanel->setVisible( true );
	g_rootPanel->setCursor( new Cursor( Cursor::DC_NONE ));

	staticApp.start();
	staticApp.setMinimumTickMillisInterval( 0 );

	g_surface = new XashSurface( g_rootPanel );
	g_rootPanel->setSurfaceBaseTraverse( g_surface );
	g_engine->DrawInit();

	// Keep the menu overlay separate from ordinary in-game VGUI painting.
	g_menuPanel = new Panel( 0, 0, width, height );
	g_menuPanel->setPaintBorderEnabled( false );
	g_menuPanel->setPaintBackgroundEnabled( false );
	g_menuPanel->setPaintEnabled( false );
	g_menuPanel->setVisible( false );
	g_menuPanel->setParent( g_rootPanel );

	// The title uses native VGUI Button controls, following the Source GameUI
	// structure. The separate menu panel keeps them out of in-game VGUI painting.
	g_menuTitle = new Button( "", 0, 0 );
	g_menuTitle->setButtonBorderEnabled( false );
	g_menuTitle->setPaintBorderEnabled( false );
	g_menuTitle->setPaintBackgroundEnabled( false );
	g_menuTitle->setTextAlignment( Label::LEFT );
	g_menuTitle->setContentAlignment( Label::TOPLEFT );
	g_menuTitle->setContentFitted( true );
	g_menuTitle->setParent( g_menuPanel );

	g_menuTitle2 = new Button( "", 0, 0 );
	g_menuTitle2->setButtonBorderEnabled( false );
	g_menuTitle2->setPaintBorderEnabled( false );
	g_menuTitle2->setPaintBackgroundEnabled( false );
	g_menuTitle2->setTextAlignment( Label::LEFT );
	g_menuTitle2->setContentAlignment( Label::TOPLEFT );
	g_menuTitle2->setContentFitted( true );
	g_menuTitle2->setVisible( false );
	g_menuTitle2->setParent( g_menuPanel );
}

static void XashShutdown( void )
{
	staticApp.stop();

	if( g_menuPanel && g_menuTitle )
	{
		g_menuPanel->removeChild( g_menuTitle );
		delete g_menuTitle;
	}

	if( g_menuPanel && g_menuTitle2 )
	{
		g_menuPanel->removeChild( g_menuTitle2 );
		delete g_menuTitle2;
	}

	g_menuTitle = nullptr;
	g_menuTitle2 = nullptr;
	delete g_menuTitleFont;
	g_menuTitleFont = nullptr;
	g_menuTitleText[0] = '\0';
	g_menuTitleText2[0] = '\0';
	g_menuTitleFontName[0] = '\0';
	g_menuTitleFontSize = 0;
	g_menuTitleFontWeight = 0;

	if( g_rootPanel && g_menuPanel )
		g_rootPanel->removeChild( g_menuPanel );

	delete g_menuPanel;
	g_menuPanel = nullptr;

	delete g_rootPanel;
	g_rootPanel = nullptr;

	delete g_surface;
	g_surface = nullptr;
}

static void *XashGetPanel( void )
{
	return (void *)g_rootPanel;
}

static void XashPaint( void )
{
	if( !g_engine->IsInGame() || !g_rootPanel || !g_surface )
		return;

	Panel *panel = g_surface->getPanel();

	if( !panel )
		return;

	int width, height;

	g_rootPanel->getSize( width, height );

	g_scissor.enable();

	staticApp.externalTick();

	panel->setBounds( 0, 0, width, height );
	panel->repaint();
	panel->paintTraverse();

	g_scissor.disable();
}

static void XashSetMenuTitleText( Button *button, char *cachedText, const char *text )
{
	if( !button )
		return;

	if( !text )
		text = "";

	if( strcmp( cachedText, text ) == 0 )
		return;

	snprintf( cachedText, 64, "%s", text );
	button->setText( cachedText );
}

static void XashSetMenuTitleColor( Button *button, const int color[3], float alpha )
{
	if( !button || !color )
		return;

	if( alpha < 0.0f )
		alpha = 0.0f;
	else if( alpha > 1.0f )
		alpha = 1.0f;

	int opacity = (int)( alpha * 255.0f + 0.5f );

	// FreeVGUI uses the inverse alpha convention: zero is fully opaque.
	button->setFgColor( color[0], color[1], color[2], 255 - opacity );
}

static void XashPaintMenuTitle( const vgui_menu_title_t *titleInfo )
{
	if( !titleInfo || !g_rootPanel || !g_menuPanel || !g_surface || !g_menuTitle || !g_menuTitle2 )
		return;

	int width, height;
	g_rootPanel->getSize( width, height );

	char requestedFontName[sizeof( g_menuTitleFontName )];
	snprintf( requestedFontName, sizeof( requestedFontName ), "%s",
		titleInfo->font_name && titleInfo->font_name[0] ? titleInfo->font_name : "Arial" );

	int fontSize = titleInfo->font_size > 0 ? titleInfo->font_size : 36;
	int fontWeight = titleInfo->font_weight > 0 ? titleInfo->font_weight : 700;

	if( fontSize > 256 )
		fontSize = 256;
	if( fontWeight < 100 )
		fontWeight = 100;
	else if( fontWeight > 900 )
		fontWeight = 900;

	if( !g_menuTitleFont || strcmp( g_menuTitleFontName, requestedFontName ) != 0 ||
		g_menuTitleFontSize != fontSize || g_menuTitleFontWeight != fontWeight )
	{
		Font *oldFont = g_menuTitleFont;
		snprintf( g_menuTitleFontName, sizeof( g_menuTitleFontName ), "%s", requestedFontName );
		g_menuTitleFontSize = fontSize;
		g_menuTitleFontWeight = fontWeight;
		g_menuTitleFont = new Font( g_menuTitleFontName, fontSize, 0, 0.0f, fontWeight, false, false, false, false );

		g_menuTitle->setFont( g_menuTitleFont );
		g_menuTitle2->setFont( g_menuTitleFont );
		delete oldFont;
	}

	XashSetMenuTitleText( g_menuTitle, g_menuTitleText, titleInfo->title );
	XashSetMenuTitleText( g_menuTitle2, g_menuTitleText2, titleInfo->title2 );

	g_menuTitle->setVisible( g_menuTitleText[0] != '\0' );
	g_menuTitle2->setVisible( g_menuTitleText2[0] != '\0' );

	// Source's proportional layout is represented here by a 640x480 reference
	// canvas, so the title remains anchored consistently at other resolutions.
	const float xScale = (float)width / 640.0f;
	const float yScale = (float)height / 480.0f;
	g_menuTitle->setPos(
		(int)( titleInfo->x[0] * xScale + 0.5f ),
		(int)( titleInfo->y[0] * yScale + 0.5f ));
	g_menuTitle2->setPos(
		(int)( titleInfo->x[1] * xScale + 0.5f ),
		(int)( titleInfo->y[1] * yScale + 0.5f ));

	XashSetMenuTitleColor( g_menuTitle, titleInfo->color[0], titleInfo->alpha );
	XashSetMenuTitleColor( g_menuTitle2, titleInfo->color[1], titleInfo->alpha );

	// This overlay is display-only. Do not tick FreeVGUI's input loop here:
	// its root panel uses DC_NONE and would hide MainUI's cursor every frame.
	g_menuPanel->setBounds( 0, 0, width, height );
	g_menuPanel->setVisible( true );
	g_rootPanel->solveTraverse();
	g_menuPanel->repaint();

	g_scissor.enable();
	g_menuPanel->paintTraverse();
	g_scissor.disable();

	// The panel is also a child of the shared game VGUI root, but is only
	// visible to the dedicated menu paint pass.
	g_menuPanel->setVisible( false );
}

static void XashPaintMenu( void )
{
	// Version-2 compatibility: older engines cannot pass game metadata or style.
	static const vgui_menu_title_t legacyTitle = {
		"HALF-LIFE", "", "Arial", 36, 700,
		{ 53, 53 }, { 70, 112 },
		{ { 255, 255, 255 }, { 255, 255, 255 } },
		1.0f
	};

	XashPaintMenuTitle( &legacyTitle );
}

static void XashFillInterface( vgui_support_interface_t *iface, int version )
{
	iface->Startup = XashStartup;
	iface->Shutdown = XashShutdown;
	iface->GetPanel = XashGetPanel;
	iface->Paint = XashPaint;
	iface->Mouse = XashMouse;
	iface->Key = XashKey;
	iface->MouseMove = XashMouseMove;
	iface->TextInput = XashTextInput;

	if( version >= 2 )
		iface->MenuPaint = XashPaintMenu;

	if( version >= 3 )
		iface->MenuPaintTitle = XashPaintMenuTitle;
}

extern "C" int EXPORT GetVGUISupportAPI( int version, vgui_support_interface_t *iface, const vgui_support_api_t *engfuncs )
{
	// Version 1 provides the base renderer and input callbacks, version 2
	// adds menu painting, and version 3 passes live title metadata and styling.
	if( version < 1 )
		return 0;

	if( version > VGUI_SUPPORT_API_VERSION )
		version = VGUI_SUPPORT_API_VERSION;

	// the structure is owned by the engine, keep the pointer, not a copy
	g_engine = engfuncs;

	XashFillInterface( iface, version );

	return version;
}

#if defined( INTERNAL_VGUI_SUPPORT )
// what the engine probes in the client library when we're linked into it statically
#define VGUI_SUPPORT_INIT InitVGUISupportAPI
#else
#define VGUI_SUPPORT_INIT InitAPI
#endif

// legacy API, for engines that don't have GetVGUISupportAPI yet
extern "C" void EXPORT VGUI_SUPPORT_INIT( vguiapi_t *api )
{
	static vgui_support_api_t legacyEngine;
	vgui_support_interface_t iface = {};

	legacyEngine.DrawInit = api->DrawInit;
	legacyEngine.DrawShutdown = api->DrawShutdown;
	legacyEngine.SetupDrawingText = api->SetupDrawingText;
	legacyEngine.SetupDrawingRect = api->SetupDrawingRect;
	legacyEngine.SetupDrawingImage = api->SetupDrawingImage;
	legacyEngine.BindTexture = api->BindTexture;
	legacyEngine.EnableTexture = api->EnableTexture;
	legacyEngine.UploadTexture = api->UploadTexture;
	legacyEngine.DrawQuad = api->DrawQuad;
	legacyEngine.GetTextureSizes = api->GetTextureSizes;
	legacyEngine.GenerateTexture = api->GenerateTexture;
	legacyEngine.EngineMalloc = api->EngineMalloc;
	legacyEngine.CursorSelect = api->CursorSelect;
	legacyEngine.GetColor = api->GetColor;
	legacyEngine.IsInGame = api->IsInGame;
	legacyEngine.EnableTextInput = api->EnableTextInput;
	legacyEngine.GetCursorPos = api->GetCursorPos;
	legacyEngine.ProcessUtfChar = api->ProcessUtfChar;
	legacyEngine.GetClipboardText = api->GetClipboardText;
	legacyEngine.SetClipboardText = api->SetClipboardText;
	legacyEngine.GetKeyModifiers = api->GetKeyModifiers;
	legacyEngine.SetPaintOffset = api->SetPaintOffset;

	g_engine = &legacyEngine;

	XashFillInterface( &iface, 1 );

	api->Startup = iface.Startup;
	api->Shutdown = iface.Shutdown;
	api->GetPanel = iface.GetPanel;
	api->Paint = iface.Paint;
	api->Mouse = iface.Mouse;
	api->Key = iface.Key;
	api->MouseMove = iface.MouseMove;
	api->TextInput = iface.TextInput;
}
