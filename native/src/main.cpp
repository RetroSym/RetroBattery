// RetroBattery: shows the battery level as a card on the Nokia 808 (Belle)
// homescreen. Runs in the background, draws the card into a PNG and
// publishes it through the "wideimage" homescreen widget template.

#include <e32base.h>
#include <f32file.h>
#include <fbs.h>
#include <bitdev.h>
#include <bitstd.h>
#include <gdi.h>
#include <imageconversion.h>
#include <etel3rdparty.h>

#include "hsbridge.h"

_LIT(KDir, "C:\\data\\retrobattery\\");
_LIT(KLog, "C:\\data\\retrobattery\\log.txt");

static const TInt KW = 312;
static const TInt KH = 82;
// Starting guess for a full battery (808, mixed use) before a drain rate is known.
static const TInt KFullChargeMins = 26 * 60;
_LIT(KRateFile, "C:\\data\\retrobattery\\rate.txt");

// Learned drain rate in seconds per 1% of battery, kept across reboots.
static TInt LoadRate()
    {
    RFs fs;
    if (fs.Connect() != KErrNone) return 0;
    TInt rate = 0;
    RFile f;
    if (f.Open(fs, KRateFile, EFileRead) == KErrNone)
        {
        TBuf8<16> b;
        if (f.Read(b) == KErrNone)
            {
            TLex8 lex(b);
            if (lex.Val(rate) != KErrNone || rate < 0) rate = 0;
            }
        f.Close();
        }
    fs.Close();
    return rate;
    }

static void SaveRate(TInt aRate)
    {
    RFs fs;
    if (fs.Connect() != KErrNone) return;
    RFile f;
    if (f.Replace(fs, KRateFile, EFileWrite) == KErrNone)
        {
        TBuf8<16> b;
        b.Num(aRate);
        f.Write(b);
        f.Close();
        }
    fs.Close();
    }

static void Log(const TDesC8& aText)
    {
    RFs fs;
    if (fs.Connect() != KErrNone) return;
    RFile f;
    TInt err = f.Open(fs, KLog, EFileWrite);
    if (err == KErrNotFound) err = f.Create(fs, KLog, EFileWrite);
    if (err == KErrNone)
        {
        TInt pos = 0;
        f.Seek(ESeekEnd, pos);
        f.Write(aText);
        f.Write(_L8("\n"));
        f.Close();
        }
    fs.Close();
    }

extern "C" void hs_log(const char* aText)
    {
    Log(TPtrC8((const TUint8*)aText, User::StringLength((const TUint8*)aText)));
    }

// ---------------------------------------------------------------------------
// Card drawing

static TRgb Mix(TRgb a, TRgb b, TInt t, TInt n)
    {
    return TRgb(a.Red() + (b.Red() - a.Red()) * t / n,
                a.Green() + (b.Green() - a.Green()) * t / n,
                a.Blue() + (b.Blue() - a.Blue()) * t / n);
    }

static CFont* GetFont(CFbsBitmapDevice* aDev, TInt aPx, TBool aBold)
    {
    TFontSpec spec(KNullDesC, aPx);
    if (aBold) spec.iFontStyle.SetStrokeWeight(EStrokeWeightBold);
    CFont* font = NULL;
    aDev->GetNearestFontToDesignHeightInPixels(font, spec);
    return font;
    }

// Draws the card and writes it to aPath as PNG.
static void RenderL(const TDesC& aPath, TInt aPct, TBool aCharging,
                    const TDesC& aSub)
    {
    TBool low = (!aCharging && aPct <= 15);
    TRgb bg(0x18, 0x19, 0x18);
    TRgb glow = low ? TRgb(0x3d, 0x1d, 0x1d) : TRgb(0x1f, 0x3a, 0x26);
    TRgb accent = low ? TRgb(0xff, 0x5a, 0x4f) : TRgb(0x3e, 0xe0, 0x6a);
    TRgb accent2 = low ? TRgb(0xff, 0x7a, 0x6e) : TRgb(0x74, 0xf5, 0x9a);

    CFbsBitmap* bmp = new (ELeave) CFbsBitmap;
    CleanupStack::PushL(bmp);
    User::LeaveIfError(bmp->Create(TSize(KW, KH), EColor16M));
    CFbsBitmapDevice* dev = CFbsBitmapDevice::NewL(bmp);
    CleanupStack::PushL(dev);
    CFbsBitGc* gc = NULL;
    User::LeaveIfError(dev->CreateContext(gc));
    CleanupStack::PushL(gc);

    // Background: dark with a soft tint rising from the bottom-left.
    gc->SetPenStyle(CGraphicsContext::ESolidPen);
    for (TInt x = 0; x < KW; x++)
        {
        TInt t = KW - x;               // stronger on the left
        TInt n = KW;
        TRgb top = Mix(bg, glow, t / 3, n);
        TRgb bot = Mix(bg, glow, t, n);
        for (TInt y = 0; y < KH; y += 2)
            {
            gc->SetPenColor(Mix(top, bot, y, KH));
            gc->DrawLine(TPoint(x, y), TPoint(x, y + 2));
            }
        }

    // Texts.
    CFont* fLabel = GetFont(dev, 14, EFalse);
    CFont* fBig = GetFont(dev, 34, ETrue);
    CFont* fSub = GetFont(dev, 13, EFalse);
    gc->SetBrushStyle(CGraphicsContext::ENullBrush);

    gc->UseFont(fLabel);
    gc->SetPenColor(TRgb(0xe6, 0xe6, 0xe6));
    gc->DrawText(_L("Battery"), TPoint(14, 4 + fLabel->AscentInPixels()));

    TBuf<8> pct;
    pct.Num(aPct);
    pct.Append('%');
    gc->UseFont(fBig);
    gc->SetPenColor(accent);
    TInt bigBase = 20 + fBig->AscentInPixels();
    gc->DrawText(pct, TPoint(12, bigBase));

    gc->UseFont(fSub);
    gc->SetPenColor(TRgb(0x9a, 0x9a, 0x9a));
    TInt sw = fSub->TextWidthInPixels(aSub);
    gc->DrawText(aSub, TPoint(KW - 14 - sw, bigBase - 4));
    gc->DiscardFont();

    // Pill bar.
    TRect track(12, KH - 18, KW - 12, KH - 6);
    gc->SetPenStyle(CGraphicsContext::ENullPen);
    gc->SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc->SetBrushColor(TRgb(0x2b, 0x2d, 0x2b));
    gc->DrawRoundRect(track, TSize(6, 6));
    TInt inner = track.Width() - 6;
    TInt fill = inner * aPct / 100;
    if (fill < 8) fill = 8;
    gc->SetPenStyle(CGraphicsContext::ESolidPen);
    for (TInt i = 0; i < fill; i++)
        {
        gc->SetPenColor(Mix(accent, accent2, i, inner));
        TInt x = track.iTl.iX + 3 + i;
        TInt edge = (i < 3 || i > fill - 4) ? 1 : 0;   // rounded ends
        gc->DrawLine(TPoint(x, track.iTl.iY + 3 + edge),
                     TPoint(x, track.iBr.iY - 3 - edge));
        }

    dev->ReleaseFont(fLabel);
    dev->ReleaseFont(fBig);
    dev->ReleaseFont(fSub);
    CleanupStack::PopAndDestroy(gc);
    CleanupStack::PopAndDestroy(dev);

    // Encode PNG in its own thread so we can wait synchronously.
    RFs fs;
    User::LeaveIfError(fs.Connect());
    CleanupClosePushL(fs);
    CImageEncoder* enc = CImageEncoder::FileNewL(fs, aPath,
        CImageEncoder::EOptionAlwaysThread, KImageTypePNGUid);
    CleanupStack::PushL(enc);
    TRequestStatus st;
    enc->Convert(&st, *bmp);
    User::WaitForRequest(st);
    User::LeaveIfError(st.Int());
    CleanupStack::PopAndDestroy(enc);
    CleanupStack::PopAndDestroy(&fs);
    CleanupStack::PopAndDestroy(bmp);
    }

// ---------------------------------------------------------------------------
// Homescreen publishing

class CEngine : public CActive
    {
public:
    static CEngine* NewL();
    ~CEngine();
    void Republish();

private:
    CEngine();
    void ConstructL();
    void RunL();
    void DoCancel();
    TInt RunError(TInt aError);
    void UpdateL();
    void PublishL(const TDesC& aPath);

    enum TState { EGetting, EWaiting };
    TState iState;
    CTelephony* iTel;
    CTelephony::TBatteryInfoV1 iBatt;
    CTelephony::TBatteryInfoV1Pckg iBattPckg;
    TInt iFlip;
    TBool iHaveImage;
    TBuf<64> iLastPath;
    // Discharge-rate estimate.
    TInt iStartPct;
    TTime iStartTime;
    TBool iWasCharging;
    TInt iRate;          // learned seconds per 1%, 0 = not learned yet
    TInt iRateUsed;      // percent already folded into iRate this discharge
    };

// Homescreen events: 1 = widget added, 4 = homescreen resumed reading.
static void OnHsEvent(TInt aEvent, TAny* aCtx)
    {
    if (aEvent == 1 || aEvent == 4)
        static_cast<CEngine*>(aCtx)->Republish();
    }

CEngine::CEngine()
    : CActive(EPriorityStandard), iBattPckg(iBatt), iStartPct(-1)
    {
    CActiveScheduler::Add(this);
    }

CEngine* CEngine::NewL()
    {
    CEngine* self = new (ELeave) CEngine;
    CleanupStack::PushL(self);
    self->ConstructL();
    CleanupStack::Pop(self);
    return self;
    }

void CEngine::ConstructL()
    {
    RFs fs;
    User::LeaveIfError(fs.Connect());
    fs.MkDirAll(KDir);
    fs.Close();
    Log(_L8("start"));
    iRate = LoadRate();

    if (hs_init(OnHsEvent, this) != 0)
        {
        Log(_L8("publisher create failed"));
        User::Leave(KErrGeneral);
        }
    iTel = CTelephony::NewL();
    iState = EGetting;
    iTel->GetBatteryInfo(iStatus, iBattPckg);
    SetActive();
    }

CEngine::~CEngine()
    {
    Cancel();
    delete iTel;
    hs_close();
    }

void CEngine::DoCancel()
    {
    if (iState == EGetting)
        iTel->CancelAsync(CTelephony::EGetBatteryInfoCancel);
    else
        iTel->CancelAsync(CTelephony::EBatteryInfoChangeCancel);
    }

TInt CEngine::RunError(TInt aError)
    {
    TBuf8<40> b;
    b.Format(_L8("error %d"), aError);
    Log(b);
    // Keep listening.
    iState = EWaiting;
    iTel->NotifyChange(iStatus, CTelephony::EBatteryInfoChange, iBattPckg);
    SetActive();
    return KErrNone;
    }

void CEngine::RunL()
    {
    if (iStatus.Int() == KErrNone)
        UpdateL();
    else
        {
        TBuf8<40> b;
        b.Format(_L8("battery status %d"), iStatus.Int());
        Log(b);
        }
    iState = EWaiting;
    iTel->NotifyChange(iStatus, CTelephony::EBatteryInfoChange, iBattPckg);
    SetActive();
    }

void CEngine::UpdateL()
    {
    TInt pct = iBatt.iChargeLevel;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    TBool charging = (iBatt.iStatus == CTelephony::EBatteryConnectedButExternallyPowered);

    TTime now;
    now.UniversalTime();
    if (charging || iWasCharging || iStartPct < 0 || pct > iStartPct)
        {
        iStartPct = pct;
        iStartTime = now;
        iRateUsed = 0;
        }
    iWasCharging = charging;

    TBuf<32> sub;
    if (charging)
        sub = _L("Charging");
    else
        {
        TTimeIntervalMinutes mins;
        now.MinutesFrom(iStartTime, mins);
        TInt used = iStartPct - pct;
        TInt left;                                // minutes
        if (used >= 2 && mins.Int() >= 20)
            {
            // Drain rate of this discharge; fold it into the saved rate
            // each time another 2% has gone, so the next unplug starts
            // from the phone's own history.
            TInt rate = mins.Int() * 60 / used;   // seconds per 1%
            if (used - iRateUsed >= 2)
                {
                iRate = iRate ? (iRate * 3 + rate) / 4 : rate;
                iRateUsed = used;
                SaveRate(iRate);
                }
            left = pct * rate / 60;
            }
        else if (iRate > 0)
            left = pct * iRate / 60;              // learned from past use
        else
            left = pct * KFullChargeMins / 100;   // first unplug ever
        if (left >= 120)
            sub.Format(_L("%d h remaining"), left / 60);
        else
            sub.Format(_L("%d min remaining"), left);
        }

    // Alternate file names so the homescreen reloads the image.
    iFlip = !iFlip;
    iLastPath.Copy(KDir);
    iLastPath.Append(iFlip ? _L("card1.png") : _L("card0.png"));
    RenderL(iLastPath, pct, charging, sub);
    iHaveImage = ETrue;
    PublishL(iLastPath);

    TBuf8<80> b;
    b.Format(_L8("pct %d charging %d"), pct, charging);
    Log(b);
    }

void CEngine::PublishL(const TDesC& aPath)
    {
    TBuf8<65> p8;
    p8.Copy(aPath);
    TInt err = hs_publish_image((const char*)p8.PtrZ());
    if (err != 0)
        {
        TBuf8<40> b;
        b.Format(_L8("publish failed %d"), err);
        Log(b);
        }
    }

void CEngine::Republish()
    {
    if (iHaveImage)
        {
        TRAP_IGNORE(PublishL(iLastPath));
        }
    }

// ---------------------------------------------------------------------------

static void RunL()
    {
    CActiveScheduler* s = new (ELeave) CActiveScheduler;
    CleanupStack::PushL(s);
    CActiveScheduler::Install(s);
    User::LeaveIfError(RFbsSession::Connect());
    CEngine* e = CEngine::NewL();
    CleanupStack::PushL(e);
    CActiveScheduler::Start();
    CleanupStack::PopAndDestroy(e);
    RFbsSession::Disconnect();
    CleanupStack::PopAndDestroy(s);
    }

GLDEF_C TInt E32Main()
    {
    // Only one copy runs.
    RMutex m;
    if (m.CreateGlobal(_L("RetroBatteryRunning")) != KErrNone) return KErrNone;
    CTrapCleanup* tc = CTrapCleanup::New();
    TRAPD(err, RunL());
    if (err != KErrNone)
        {
        TBuf8<40> b;
        b.Format(_L8("exit %d"), err);
        Log(b);
        }
    delete tc;
    m.Close();
    return err;
    }
