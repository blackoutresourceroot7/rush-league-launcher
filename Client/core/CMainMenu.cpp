/*****************************************************************************
 *
 *  PROJECT:     RUSH League Client (MTA fork)
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        core/CMainMenu.cpp
 *  PURPOSE:     RUSH League 2D Main menu graphical user interface (Figma 2310:78)
 *
 *****************************************************************************/

#include "StdInc.h"
#include <game/CGame.h>
#include "CNewsBrowser.h"
#include "CLanguageSelector.h"
#include "CDiscordRichPresence.h"

#define RUSH_NATIVE_X 1200.0f
#define RUSH_NATIVE_Y 720.0f

#define RUSH_SERVER_HOST "127.0.0.1"
#define RUSH_SERVER_PORT 22003

#define CORE_MTA_BG_MAX_ALPHA    1.00f
#define CORE_MTA_BG_INGAME_ALPHA 0.96f
#define CORE_MTA_FADER           0.08f

#define CORE_MTA_STATIC_BG       "cgui\\images\\rush_bg.png"
#define CORE_MTA_FILLER          "cgui\\images\\mta_filler.png"
#define RUSH_BTN_PLAY            "cgui\\images\\rush_btn_jogar.png"
#define RUSH_BTN_RESUME          "cgui\\images\\rush_btn_voltar.png"
#define RUSH_BTN_DISCONNECT      "cgui\\images\\rush_btn_desconectar.png"
#define RUSH_BTN_SETTINGS        "cgui\\images\\rush_btn_settings.png"
#define RUSH_BTN_QUIT            "cgui\\images\\rush_btn_quit.png"

// Keep button mapping simple and direct inside CMainMenu.cpp (no header change)
static sMenuItem* g_pRushPlayItem = nullptr;
static sMenuItem* g_pRushResumeItem = nullptr;
static sMenuItem* g_pRushSettingsItem = nullptr;
static sMenuItem* g_pRushQuitItem = nullptr;

CMainMenu::CMainMenu(CGUI* pManager)
{
    m_pNewsBrowser = new CNewsBrowser();
    m_pLanguageSelector = nullptr;
    m_pLogo = nullptr;
    m_pLatestNews = nullptr;
    m_pVersion = nullptr;
    m_pMenuArea = nullptr;
    m_pDisconnect = nullptr;
    m_pHoveredItem = nullptr;
    m_bMouseOverMenu = false;

    for (uint i = 0; i < CORE_MTA_NEWS_ITEMS; ++i)
    {
        m_pNewsItemLabels[i] = nullptr;
        m_pNewsItemShadowLabels[i] = nullptr;
        m_pNewsItemDateLabels[i] = nullptr;
        m_pNewsItemNEWLabels[i] = nullptr;
    }

    ulPreviousTick = GetTickCount32();
    m_iMoveStartPos = 0;
    m_iMoveTargetPos = 0;
    m_ulMoveStartTick = 0;
    m_iFirstItemCentre = 0;
    m_iSecondItemCentre = 0;
    m_menuAX = 0;
    m_menuAY = 0;
    m_menuBX = 0;
    m_menuBY = 0;

    m_pManager = pManager;
    m_bIsVisible = true;
    m_bIsFullyVisible = false;
    m_bIsIngame = false;
    m_bFrameDelay = false;
    m_bIsInSubWindow = false;
    m_bHideGame = true;
    m_fFader = 0.0f;
    m_ucFade = FADE_INVISIBLE;
    m_bCursorAlphaReset = false;

    // Fit 1200x720 stage cleanly into any monitor resolution
    CVector2D ScreenSize = m_pManager->GetResolution();
    m_ScreenSize = ScreenSize;

    float fScaleX = ScreenSize.fX / RUSH_NATIVE_X;
    float fScaleY = ScreenSize.fY / RUSH_NATIVE_Y;
    float fScale = std::min(fScaleX, fScaleY);
    if (fScale <= 0.0f)
        fScale = 1.0f;

    m_iMenuSizeX = static_cast<int>(RUSH_NATIVE_X * fScale);
    m_iMenuSizeY = static_cast<int>(RUSH_NATIVE_Y * fScale);
    m_iXOff = static_cast<int>((ScreenSize.fX - m_iMenuSizeX) * 0.5f);
    m_iYOff = static_cast<int>((ScreenSize.fY - m_iMenuSizeY) * 0.5f);

    // Fullscreen dark backdrop (#101010 filler)
    m_pFiller = reinterpret_cast<CGUIStaticImage*>(pManager->CreateStaticImage());
    m_pFiller->LoadFromFile(CORE_MTA_FILLER);
    m_pFiller->SetProperty("InheritsAlpha", "False");
    m_pFiller->SetPosition(CVector2D(0.0f, 0.0f), false);
    m_pFiller->SetSize(ScreenSize, false);
    m_pFiller->SetZOrderingEnabled(false);
    m_pFiller->SetAlwaysOnTop(true);
    m_pFiller->MoveToBack();
    m_pFiller->SetAlpha(0.0f);
    m_pFiller->SetVisible(false);

    m_pFiller2 = reinterpret_cast<CGUIStaticImage*>(pManager->CreateStaticImage());
    m_pFiller2->LoadFromFile(CORE_MTA_FILLER);
    m_pFiller2->SetPosition(CVector2D(0.0f, 0.0f), false);
    m_pFiller2->SetSize(CVector2D(0.0f, 0.0f), false);
    m_pFiller2->SetVisible(false);

    // Main RUSH background artwork (cover full screen — zero black bars, zero stretch)
    float fCoverScale = std::max(fScaleX, fScaleY);
    float fBgW = RUSH_NATIVE_X * fCoverScale;
    float fBgH = RUSH_NATIVE_Y * fCoverScale;
    float fBgX = (ScreenSize.fX - fBgW) * 0.5f;
    float fBgY = (ScreenSize.fY - fBgH) * 0.5f;
    m_pBackground = reinterpret_cast<CGUIStaticImage*>(pManager->CreateStaticImage());
    m_pBackground->LoadFromFile(CORE_MTA_STATIC_BG);
    m_pBackground->SetProperty("InheritsAlpha", "False");
    m_pBackground->SetPosition(CVector2D(fBgX, fBgY), false);
    m_pBackground->SetSize(CVector2D(fBgW, fBgH), false);
    m_pBackground->SetZOrderingEnabled(false);
    m_pBackground->SetAlwaysOnTop(true);
    m_pBackground->MoveToBack();
    m_pBackground->SetAlpha(0.0f);
    m_pBackground->SetVisible(false);

    // Canvas overlaid on the exact 1200x720 frame
    m_pCanvas = reinterpret_cast<CGUIScrollPane*>(pManager->CreateScrollPane());
    m_pCanvas->SetProperty("ContentPaneAutoSized", "False");
    m_pCanvas->SetPosition(CVector2D(static_cast<float>(m_iXOff), static_cast<float>(m_iYOff)), false);
    m_pCanvas->SetSize(CVector2D(static_cast<float>(m_iMenuSizeX), static_cast<float>(m_iMenuSizeY)), false);
    m_pCanvas->SetZOrderingEnabled(false);
    m_pCanvas->SetAlwaysOnTop(true);
    m_pCanvas->MoveToBack();
    m_pCanvas->SetVisible(false);

    auto createRushButton = [this, pManager, fScale](unsigned char menuType, const char* szPath, float fX, float fY, float fW, float fH) -> sMenuItem*
    {
        CGUIStaticImage* pImg = reinterpret_cast<CGUIStaticImage*>(pManager->CreateStaticImage(m_pCanvas));
        pImg->LoadFromFile(szPath);
        pImg->SetProperty("InheritsAlpha", "False");
        pImg->SetPosition(CVector2D(fX * fScale, fY * fScale), false);
        pImg->SetSize(CVector2D(fW * fScale, fH * fScale), false);
        pImg->SetAlpha(0.96f);
        pImg->SetZOrderingEnabled(false);

        auto* pItem = new sMenuItem();
        pItem->menuType = menuType;
        pItem->drawPositionX = static_cast<int>(fX * fScale);
        pItem->drawPositionY = static_cast<int>(fY * fScale);
        pItem->nativeSizeX = static_cast<int>(fW);
        pItem->nativeSizeY = static_cast<int>(fH);
        pItem->image = pImg;
        pItem->animProgress = 0.0f;

        pImg->SetMouseEnterHandler(GUI_CALLBACK(&CMainMenu::OnMenuEnter, this));
        pImg->SetMouseLeaveHandler(GUI_CALLBACK(&CMainMenu::OnMenuExit, this));
        return pItem;
    };

    // Play (JOGAR) button — Figma 2310:78: left=91, top=454, w=294, h=76
    g_pRushPlayItem = createRushButton(MENU_ITEM_QUICK_CONNECT, RUSH_BTN_PLAY, 91.0f, 454.0f, 294.0f, 76.0f);
    g_pRushPlayItem->image->SetClickHandler(GUI_CALLBACK_MOUSE(&CMainMenu::OnMenuClick, this));
    m_menuItems.push_back(g_pRushPlayItem);

    // Resume (VOLTAR) button — shown only when ingame (ESC)
    g_pRushResumeItem = createRushButton(MENU_ITEM_ABOUT, RUSH_BTN_RESUME, 91.0f, 454.0f, 294.0f, 76.0f);
    g_pRushResumeItem->image->SetClickHandler(GUI_CALLBACK(&CMainMenu::OnResumeButtonClick, this));
    g_pRushResumeItem->image->SetVisible(false);
    m_menuItems.push_back(g_pRushResumeItem);

    // Disconnect (DESCONECTAR) button — shown only when ingame (ESC)
    m_pDisconnect = createRushButton(MENU_ITEM_DISCONNECT, RUSH_BTN_DISCONNECT, 91.0f, 540.0f, 294.0f, 40.0f);
    m_pDisconnect->image->SetClickHandler(GUI_CALLBACK_MOUSE(&CMainMenu::OnMenuClick, this));
    m_pDisconnect->image->SetVisible(false);

    // Settings gear button (top-right bar) — left=1076, top=18, w=42, h=40
    g_pRushSettingsItem = createRushButton(MENU_ITEM_SETTINGS, RUSH_BTN_SETTINGS, 1076.0f, 18.0f, 42.0f, 40.0f);
    g_pRushSettingsItem->image->SetClickHandler(GUI_CALLBACK(&CMainMenu::OnSettingsButtonClick, this));
    m_menuItems.push_back(g_pRushSettingsItem);

    // Quit X button (top-right bar) — left=1126, top=18, w=42, h=40
    g_pRushQuitItem = createRushButton(MENU_ITEM_QUIT, RUSH_BTN_QUIT, 1126.0f, 18.0f, 42.0f, 40.0f);
    g_pRushQuitItem->image->SetClickHandler(GUI_CALLBACK(&CMainMenu::OnQuitButtonClick, this));
    m_menuItems.push_back(g_pRushQuitItem);

    // Submenus (keep Settings available; keep ServerBrowser hidden/disabled)
    m_ServerBrowser.SetVisible(false);
    m_ServerInfo.Hide();
    m_Settings.SetVisible(false);
    m_Credits.SetVisible(false);
    m_pNewsBrowser->SetVisible(false);

    // Store graphics subsystem
    m_pGraphics = CGraphics::GetSingletonPtr();

    // Ensure initial offline state
    m_bIsIngame = true;
    SetIsIngame(false);

    // Discord RPC
    if (g_pCore->GetCVars()->GetValue("allow_discord_rpc", false))
    {
        auto discord = g_pCore->GetDiscord();
        if (!discord->IsDiscordRPCEnabled())
            discord->SetDiscordRPCEnabled(true);

        discord->SetPresenceState("RUSH League", false);
        discord->SetPresenceStartTimestamp(0);
    }
}

CMainMenu::~CMainMenu()
{
    auto destroyElement = [this](auto*& element)
    {
        if (!element)
            return;
        m_pManager->DestroyElementRecursive(element);
        element = nullptr;
    };

    for (uint i = 0; i < CORE_MTA_NEWS_ITEMS; ++i)
    {
        destroyElement(m_pNewsItemLabels[i]);
        destroyElement(m_pNewsItemShadowLabels[i]);
        destroyElement(m_pNewsItemDateLabels[i]);
        destroyElement(m_pNewsItemNEWLabels[i]);
    }

    for (sMenuItem* pItem : m_menuItems)
    {
        if (!pItem || pItem == m_pDisconnect)
            continue;
        if (pItem->image)
        {
            m_pManager->DestroyElementRecursive(pItem->image);
            pItem->image = nullptr;
        }
        delete pItem;
    }
    m_menuItems.clear();
    m_unhoveredItems.clear();
    m_pHoveredItem = nullptr;

    g_pRushPlayItem = nullptr;
    g_pRushResumeItem = nullptr;
    g_pRushSettingsItem = nullptr;
    g_pRushQuitItem = nullptr;

    if (m_pDisconnect)
    {
        if (m_pDisconnect->image)
        {
            m_pManager->DestroyElementRecursive(m_pDisconnect->image);
            m_pDisconnect->image = nullptr;
        }
        delete m_pDisconnect;
        m_pDisconnect = nullptr;
    }

    delete m_pLanguageSelector;
    m_pLanguageSelector = nullptr;

    delete m_pNewsBrowser;
    m_pNewsBrowser = nullptr;

    destroyElement(m_pMenuArea);
    destroyElement(m_pLogo);
    destroyElement(m_pLatestNews);
    destroyElement(m_pVersion);

    destroyElement(m_pCanvas);
    destroyElement(m_pBackground);
    destroyElement(m_pFiller);
    destroyElement(m_pFiller2);
}

void CMainMenu::SetMenuVerticalPosition(int)
{
    // Fixed Figma layout — no vertical shifting
}

void CMainMenu::SetMenuUnhovered()
{
    for (sMenuItem* pItem : m_menuItems)
    {
        if (pItem && pItem->image)
            pItem->image->SetAlpha(0.96f);
    }
    if (m_pDisconnect && m_pDisconnect->image)
        m_pDisconnect->image->SetAlpha(0.96f);
    m_pHoveredItem = nullptr;
}

void CMainMenu::Update()
{
    if (m_bFrameDelay)
    {
        m_bFrameDelay = false;
        return;
    }

    CGame*            pGame = CCore::GetSingleton().GetGame();
    SystemState::Enum systemState = pGame->GetSystemState();

    m_Settings.Update();

    if (m_bHideGame)
        m_pGraphics->DrawRectangle(0, 0, m_ScreenSize.fX, m_ScreenSize.fY, 0xFF101010);

    // Fade in
    if (m_ucFade == FADE_IN)
    {
        m_fFader += CORE_MTA_FADER;
        float fFadeTarget = m_bIsIngame ? CORE_MTA_BG_INGAME_ALPHA : CORE_MTA_BG_MAX_ALPHA;
        float fClamped = Clamp<float>(0.0f, m_fFader, CORE_MTA_BG_MAX_ALPHA);

        m_pFiller->SetAlpha(fClamped);
        m_pCanvas->SetAlpha(fClamped);
        m_pBackground->SetAlpha(fClamped);

        if (m_fFader > 0.0f)
        {
            m_bIsVisible = true;
            if (!m_bCursorAlphaReset)
            {
                if (CGUI* pGUI = g_pCore->GetGUI())
                {
                    pGUI->SetCursorAlpha(1.0f);
                    m_bCursorAlphaReset = true;
                }
            }
        }

        if (m_fFader >= fFadeTarget)
        {
            m_ucFade = FADE_VISIBLE;
            m_bIsVisible = true;
            m_bIsFullyVisible = true;
        }
    }
    // Fade out
    else if (m_ucFade == FADE_OUT)
    {
        m_fFader -= CORE_MTA_FADER;
        float fClamped = Clamp<float>(0.0f, m_fFader, CORE_MTA_BG_MAX_ALPHA);

        m_pFiller->SetAlpha(fClamped);
        m_pCanvas->SetAlpha(fClamped);
        m_pBackground->SetAlpha(fClamped);

        if (m_fFader < 1.0f)
        {
            m_bIsVisible = false;
            m_bCursorAlphaReset = false;
        }

        if (m_fFader <= 0.0f)
        {
            m_bIsFullyVisible = false;
            m_ucFade = FADE_INVISIBLE;
            m_bIsVisible = false;

            m_pFiller->SetVisible(false);
            m_pCanvas->SetVisible(false);
            m_pBackground->SetVisible(false);
        }
    }

    if ((systemState == SystemState::GS_FRONTEND || systemState == SystemState::GS_PLAYING_GAME) && !m_bIsIngame)
    {
        if (!m_bStarted)
        {
            m_bStarted = true;
            GetVersionUpdater()->EnableChecking(false);
        }
    }

    if (m_bIsVisible && systemState != SystemState::GS_INIT_PLAYING_GAME)
    {
        if (systemState == SystemState::GS_FRONTEND || (systemState == SystemState::GS_PLAYING_GAME && !m_bIsIngame))
        {
            if (m_ucFade == FADE_INVISIBLE)
                Show(false);
        }
        else
        {
            if (m_ucFade == FADE_INVISIBLE)
                Show(true);
        }
    }
    else
    {
        if (m_ucFade == FADE_VISIBLE)
            Hide();
    }

    ulPreviousTick = GetTickCount32();
}

void CMainMenu::Show(bool bOverlay)
{
    SetVisible(true, bOverlay);
}

void CMainMenu::Hide()
{
    SetVisible(false);
}

void CMainMenu::OnEscapePressedOffLine()
{
    m_ServerBrowser.SetVisible(false);
    m_Credits.SetVisible(false);
    m_pNewsBrowser->SetVisible(false);
    m_Settings.SetVisible(false);
}

void CMainMenu::SetVisible(bool bVisible, bool bOverlay, bool bFrameDelay)
{
    CMultiplayer* pMultiplayer = CCore::GetSingleton().GetMultiplayer();
    CQuestionBox* pQuestionBox = CCore::GetSingleton().GetLocalGUI()->GetMainMenu()->GetQuestionWindow();
    pMultiplayer->DisablePadHandler(bVisible);

    if ((m_ucFade == FADE_VISIBLE || m_ucFade == FADE_IN) && !bVisible)
        m_ucFade = FADE_OUT;
    else if ((m_ucFade == FADE_INVISIBLE || m_ucFade == FADE_OUT) && bVisible)
        m_ucFade = FADE_IN;

    m_bFrameDelay = bFrameDelay;
    SetMenuUnhovered();

    if (!bVisible)
    {
        m_ServerBrowser.SetVisible(false);
        m_Settings.SetVisible(false);
        m_Credits.SetVisible(false);
        m_pNewsBrowser->SetVisible(false);

        if (GetIsIngame() && pQuestionBox->IsVisible())
        {
            pQuestionBox->Reset();
            pQuestionBox->Hide();
        }
    }
    else
    {
        m_pFiller->SetVisible(true);
        m_pCanvas->SetVisible(true);
        m_pBackground->SetVisible(true);
        // Never allow server browser to show in RUSH League client
        m_ServerBrowser.SetVisible(false);
    }

    m_bHideGame = !bOverlay;
}

bool CMainMenu::IsVisible()
{
    return m_bIsVisible;
}

void CMainMenu::SetIsIngame(bool bIsIngame)
{
    if (m_bIsIngame == bIsIngame)
        return;

    m_bIsIngame = bIsIngame;
    m_Settings.SetIsModLoaded(bIsIngame);
    CCore::GetSingleton().GetFPSLimiter()->Reset();

    if (g_pRushPlayItem && g_pRushPlayItem->image)
        g_pRushPlayItem->image->SetVisible(!bIsIngame);
    if (g_pRushResumeItem && g_pRushResumeItem->image)
        g_pRushResumeItem->image->SetVisible(bIsIngame);
    if (m_pDisconnect && m_pDisconnect->image)
        m_pDisconnect->image->SetVisible(bIsIngame);
}

bool CMainMenu::GetIsIngame()
{
    return m_bIsIngame;
}

bool CMainMenu::OnMenuEnter(CGUIElement* pElement)
{
    if (pElement)
        pElement->SetAlpha(1.0f);
    m_bMouseOverMenu = true;
    return true;
}

bool CMainMenu::OnMenuExit(CGUIElement* pElement)
{
    if (pElement)
        pElement->SetAlpha(0.96f);
    m_bMouseOverMenu = false;
    return true;
}

bool CMainMenu::OnMenuClick(CGUIMouseEventArgs Args)
{
    if (Args.button != LeftButton)
        return true;

    WatchDogUserDidInteractWithMenu();

    CGUIElement* pElement = Args.pWindow;
    if (g_pRushPlayItem && pElement == g_pRushPlayItem->image)
    {
        return OnQuickConnectButtonClick(pElement, true);
    }
    if (m_pDisconnect && pElement == m_pDisconnect->image)
    {
        if (g_pCore->IsConnected() && g_pCore->GetCVars()->GetValue("ask_before_disconnect", true))
        {
            AskUserIfHeWantsToDisconnect(MENU_ITEM_DISCONNECT);
            return true;
        }
        return OnDisconnectButtonClick();
    }

    return true;
}

bool CMainMenu::OnQuickConnectButtonClick(CGUIElement*, bool left)
{
    if (m_ucFade != FADE_VISIBLE || !left)
        return false;

    if (!g_pCore->IsNetworkReady())
    {
        ShowNetworkNotReadyWindow();
        return true;
    }

    // Connect directly to the RUSH League localhost server (127.0.0.1:22003)
    std::string strNick;
    CVARS_GET("nick", strNick);
    if (strNick.empty())
        strNick = "Player";

    g_pCore->GetConnectManager()->Connect(RUSH_SERVER_HOST, RUSH_SERVER_PORT, strNick.c_str(), "", false);
    return true;
}

bool CMainMenu::OnResumeButtonClick(CGUIElement*)
{
    if (m_ucFade != FADE_VISIBLE)
        return false;

    SetVisible(false);
    return true;
}

bool CMainMenu::OnBrowseServersButtonClick(CGUIElement*)
{
    // Disabled in RUSH League client — no server browser
    return false;
}

void CMainMenu::HideServerInfo()
{
    m_ServerInfo.Hide();
}

bool CMainMenu::OnDisconnectButtonClick()
{
    if (m_ucFade != FADE_VISIBLE)
        return false;

    CCommands::GetSingleton().Execute("disconnect", "");
    return true;
}

bool CMainMenu::OnHostGameButtonClick()
{
    return false;
}

bool CMainMenu::OnEditorButtonClick()
{
    return false;
}

bool CMainMenu::OnSettingsButtonClick(CGUIElement*)
{
    if (m_ucFade != FADE_VISIBLE)
        return false;

    m_Settings.SetVisible(true);
    return true;
}

bool CMainMenu::OnAboutButtonClick(CGUIElement*)
{
    return false;
}

bool CMainMenu::OnQuitButtonClick(CGUIElement*)
{
    if (m_ucFade != FADE_VISIBLE)
        return false;

    CCommands::GetSingleton().Execute("exit", "");
    return true;
}

bool CMainMenu::OnNewsButtonClick(CGUIElement*)
{
    return false;
}

sMenuItem* CMainMenu::CreateItem(unsigned char, const char*, CVector2D)
{
    return nullptr;
}

bool CMainMenu::SetItemHoverProgress(sMenuItem*, float, bool)
{
    return true;
}

void CMainMenu::SetNewsHeadline(int, const SString&, const SString&, bool)
{
    // News feed disabled in RUSH League client
}

void CMainMenu::ReloadNews()
{
    // News feed disabled in RUSH League client
}

void CMainMenu::AskUserIfHeWantsToDisconnect(uchar menuType)
{
    SStringX strMessage(
        _("Deseja realmente desconectar do servidor RUSH League?"));
    CQuestionBox* pQuestionBox = CCore::GetSingleton().GetLocalGUI()->GetMainMenu()->GetQuestionWindow();
    pQuestionBox->Reset();
    pQuestionBox->SetTitle(_("DESCONECTAR"));
    pQuestionBox->SetMessage(strMessage);
    pQuestionBox->SetButton(0, _("Nao"));
    pQuestionBox->SetButton(1, _("Sim"));
    pQuestionBox->SetCallback(StaticWantsToDisconnectCallBack, (void*)menuType);
    pQuestionBox->Show();
}

void CMainMenu::ShowNetworkNotReadyWindow()
{
    static auto HideQuestionWindow = [](void* window, uint) { reinterpret_cast<CQuestionBox*>(window)->Hide(); };

    CQuestionBox& window = m_QuestionBox;
    window.Reset();
    window.SetTitle(_("RUSH LEAGUE"));
    window.SetMessage("\n\nO modulo de rede ainda esta iniciando.\nAguarde um instante e tente novamente.");
    window.SetButton(0, _("OK"));
    window.SetCallback(HideQuestionWindow, &window);
    window.Show();
}

bool CMainMenu::WarnIfLocalServerUnsupported()
{
    return false;
}

void CMainMenu::StaticWantsToDisconnectCallBack(void* pData, uint uiButton)
{
    CLocalGUI::GetSingleton().GetMainMenu()->WantsToDisconnectCallBack(pData, uiButton);
}

void CMainMenu::WantsToDisconnectCallBack(void* pData, uint uiButton)
{
    CCore::GetSingleton().GetLocalGUI()->GetMainMenu()->GetQuestionWindow()->Reset();

    if (uiButton == 1)
    {
        int menuType = static_cast<int>(reinterpret_cast<intptr_t>(pData));
        if (menuType == MENU_ITEM_DISCONNECT)
            OnDisconnectButtonClick();
    }
}
