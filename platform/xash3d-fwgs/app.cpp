// SPDX-License-Identifier: BSD-3-Clause
// Copyright (C) 2024-2026 Alibek Omarov

#include "support.h"
#include "controls/label.h"
#include "font.h"

using namespace vgui;

const vgui_support_api_t *vgui::g_engine = nullptr;
Panel *vgui::g_rootPanel = nullptr;
XashSurface *vgui::g_surface = nullptr;

static Panel *g_menuPanel = nullptr;
static Label *g_menuTitle = nullptr;
static Font *g_menuTitleFont = nullptr;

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

	// A native VGUI label is the first step toward the Source-style text title.
	g_menuTitleFont = new Font( "Arial", 36, 0, 0.0f, 700, false, false, false, false );
	g_menuTitle = new Label( "HALF-LIFE", 53, 70 );
	g_menuTitle->setFont( g_menuTitleFont );
	g_menuTitle->setFgColor( 255, 255, 255, 0 );
	g_menuTitle->setPaintBorderEnabled( false );
	g_menuTitle->setPaintBackgroundEnabled( false );
	g_menuTitle->setParent( g_menuPanel );
}

static void XashShutdown( void )
{
	staticApp.stop();

	if( g_menuPanel && g_menuTitle )
	{
		g_menuPanel->removeChild( g_menuTitle );
		delete g_menuTitle;
	}

	g_menuTitle = nullptr;
	g_menuTitleFont = nullptr;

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

static void XashPaintMenu( void )
{
	if( !g_rootPanel || !g_menuPanel || !g_surface )
		return;

	int width, height;
	g_rootPanel->getSize( width, height );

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
}

extern "C" int EXPORT GetVGUISupportAPI( int version, vgui_support_interface_t *iface, const vgui_support_api_t *engfuncs )
{
	// Version 1 provides the base renderer and input callbacks. Version 2
	// adds the dedicated main-menu paint callback.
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
