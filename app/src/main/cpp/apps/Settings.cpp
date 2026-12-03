#include <GLES2/gl2.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <memory>

#include "Apps.h"
#include "Common.h"
#include "../shell/Programs.h"

namespace wd {

static const uint32_t kAccentColors[] = {0x0078D4, 0x8764B8, 0x107C10, 0xCA5010, 0xE3008C, 0x038387, 0xC30052, 0x6B69D6};

class SettingsWindow : public AppWindow {
public:
    SettingsWindow(const std::string& arg) {
        prefW = 800;
        prefH = 520;
        minW = 360;
        minH = 300;
        if (arg == "bluetooth") page_ = 1;
        if (arg == "personalization") page_ = 2;
        if (arg == "apps") page_ = 3;
        if (arg == "accounts") page_ = 4;
        if (arg == "time") page_ = 5;
        if (arg == "about") page_ = 6;
        if (arg == "storage" || arg == "temp" || arg == "cache") page_ = 7;
    }

    bool wantsText() const override { return findFocus_; }

    void draw(Ui& ui, const Rect& c) override {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        g.rect(c, th.mica);
        bool compact = c.w < 620;
        float navW = compact ? 60 : 250;
        Rect nav{c.x, c.y, navW, c.h};
        drawNav(ui, nav, compact);
        Rect content{c.x + navW, c.y, c.w - navW, c.h};

        const char* titles[] = {"System", "Bluetooth & devices", "Personalization", "Apps", "Accounts", "Time & language", "About",
                                "Temporary files"};
        if (ui.dragging(content)) scroll_ -= ui.dy();
        if (page_ != lastPage_) {
            scroll_ = 0;
            lastPage_ = page_;
        }
        scroll_ = clampf(scroll_, 0, std::max(0.f, contentH_ - content.h + 20));
        g.pushClip(content);
        float x = content.x + 24, y = content.y + 14 - scroll_;
        float w = content.w - 48;
        if (page_ == 7) {
            if (toolButton(ui, {x - 6, y + 2, 34, 34}, IcGlyphBack, "", false)) page_ = 0;
            g.text(x + 36, y + 2, 12, "System  >  Storage", th.textDim);
            g.textBold(x + 36, y + 16, 22, titles[page_], th.text);
        } else {
            g.textBold(x, y, 24, titles[page_], th.text);
        }
        y += 50;
        float top = y;
        switch (page_) {
            case 0: y = pageSystem(ui, x, y, w); break;
            case 1: y = pageBluetooth(ui, x, y, w); break;
            case 2: y = pagePersonal(ui, x, y, w); break;
            case 3: y = pageApps(ui, x, y, w); break;
            case 4: y = pageAccounts(ui, x, y, w); break;
            case 5: y = pageTime(ui, x, y, w); break;
            case 6: y = pageAbout(ui, x, y, w); break;
            case 7: y = pageTemp(ui, x, y, w); break;
        }
        contentH_ = y - top + 70;
        g.popClip();
    }

private:
    int page_ = 0;
    int lastPage_ = 0;
    float scroll_ = 0;
    float contentH_ = 0;
    std::string glInfo_;
    double sizeT_ = -1;
    long long cachedSize_ = 0;

    LineEdit find_;
    bool findFocus_ = false;

    static bool matches(const std::string& label, const std::string& q) {
        std::string a, b;
        for (char ch : label) a += (char)tolower((unsigned char)ch);
        for (char ch : q) b += (char)tolower((unsigned char)ch);
        size_t s = b.find_first_not_of(' ');
        if (s == std::string::npos) return true;
        b = b.substr(s);
        while (!b.empty() && b.back() == ' ') b.pop_back();
        return a.find(b) != std::string::npos;
    }

    void drawNav(Ui& ui, const Rect& r, bool compact) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        Config& cfg = shell->config();
        float y = r.y + 12;
        if (!compact) {
            drawIcon(g, IcUser, {r.x + 18, y, 56, 56}, th.text);
            g.textBold(r.x + 86, y + 10, 14, g.ellipsize(14, cfg.user, r.w - 100), th.text);
            g.text(r.x + 86, y + 32, 11.5f, "Local Account", th.textDim);
            y += 76;
        } else {
            y += 6;
        }
        IconId icons[] = {IcPC, IcGlyphBluetooth, IcGlyphBrush, IcGlyphGrid, IcUser, IcClock, IcGlyphGear};
        const char* labels[] = {"System", "Bluetooth & devices", "Personalization", "Apps", "Accounts", "Time & language", "About"};
        std::string q;
        if (!compact) {
            Rect sb{r.x + 10, y, r.w - 20, 36};
            if (ui.lineEdit(sb, find_, findFocus_, "Find a setting", 12.5f, 22, 18)) {
                for (int i = 0; i < 7; i++)
                    if (matches(labels[i], find_.text)) {
                        page_ = i;
                        break;
                    }
                findFocus_ = false;
            }
            if (findFocus_ && ui.pressedAway(sb)) findFocus_ = false;
            drawIcon(g, IcGlyphSearch, {sb.r() - 28, sb.cy() - 7, 14, 14}, th.textDim);
            q = find_.text;
            y += 48;
        }
        for (int i = 0; i < 7; i++) {
            if (!q.empty() && !matches(labels[i], q)) continue;
            Rect ir{r.x + 6, y, r.w - 12, 42};
            bool sel = page_ == i || (page_ == 7 && i == 0);
            if (sel) g.rect(ir, th.press, 5);
            if (ui.held(ir)) g.rect(ir, th.press, 5);
            if (sel) g.rect({ir.x, ir.cy() - 8, 3, 16}, th.accent, 1.5f);
            if (compact) {
                drawIcon(g, icons[i], ir.centered(18, 18), th.text);
            } else {
                drawIcon(g, icons[i], {ir.x + 14, ir.cy() - 9, 18, 18}, th.text);
                g.textIn({ir.x + 44, ir.y, ir.w - 44, ir.h}, 12.5f, labels[i], th.text);
            }
            if (ui.clicked(ir)) page_ = i;
            y += 44;
        }
    }

    float row(Ui& ui, float x, float y, float w, IconId icon, const std::string& label, const std::string& desc, float h = 64) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        card(g, th, {x, y, w, h});
        drawIcon(g, icon, {x + 18, y + h / 2 - 10, 20, 20}, th.text);
        if (desc.empty()) {
            g.textIn({x + 54, y, w * 0.5f, h}, 13, label, th.text);
        } else {
            g.text(x + 54, y + h / 2 - 18, 13, label, th.text);
            g.text(x + 54, y + h / 2 + 2, 11.5f, g.ellipsize(11.5f, desc, w * 0.55f), th.textDim);
        }
        return y + h + 4;
    }

    float pageSystem(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        Config& cfg = shell->config();
        g.textBold(x, y, 13, "Display", th.text);
        y += 26;
        float ny = row(ui, x, y, w, IcPC, "Scale", "Size of text and apps", 72);
        int opts[] = {75, 100, 125, 150};
        float bw = 62;
        float bx = x + w - 4 * (bw + 6) - 12;
        if (w < 520) bx = x + w - 4 * (bw + 6) - 6;
        for (int i = 0; i < 4; i++) {
            Rect b{bx + i * (bw + 6), y + 20, bw, 32};
            if (ui.button(b, std::to_string(opts[i]) + "%", cfg.scalePct == opts[i])) {
                cfg.scalePct = opts[i];
                shell->applyConfig();
                shell->saveConfig();
            }
        }
        y = ny;
        float ty = y;
        y = row(ui, x, y, w, IcGlyphSun, "Night light", "Use warmer colors to help block blue light");
        bool nl = shell->nightLight();
        if (ui.toggle({x + w - 64, ty + 22, 48, 20}, nl)) shell->setNightLight(nl);
        g.text(x + w - 104, ty + 23, 12, nl ? "On" : "Off", th.text);
        y += 18;

        g.textBold(x, y, 13, "Sound", th.text);
        y += 26;
        ty = y;
        y = row(ui, x, y, w, IcGlyphVolume, "System sounds", "Play sounds for startup, sign in, notifications and devices");
        bool snd = cfg.sounds;
        if (ui.toggle({x + w - 64, ty + 22, 48, 20}, snd)) {
            cfg.sounds = snd;
            shell->saveConfig();
            shell->applySoundConfig();
            if (snd) shell->playSound("notify");
        }
        g.text(x + w - 104, ty + 23, 12, cfg.sounds ? "On" : "Off", th.text);
        if (cfg.sounds) {
            ty = y;
            y = row(ui, x, y, w, IcGlyphVolume, "Try the sounds", "");
            const char* names[] = {"startup", "notify", "error", "device-in"};
            const char* labels[] = {"Startup", "Notify", "Error", "Device"};
            float bw = 74;
            for (int i = 0; i < 4; i++) {
                Rect b{x + w - (4 - i) * (bw + 6) - 10, ty + 16, bw, 32};
                if (b.x < x + 170) continue;
                if (ui.button(b, labels[i])) shell->playSound(names[i]);
            }
        }
        y += 18;

        g.textBold(x, y, 13, "Storage", th.text);
        y += 26;
        card(g, th, {x, y, w, 96});
        long long total = 0, freeB = 0;
        fs::diskUsage(shell->root(), total, freeB);
        drawIcon(g, IcDrive, {x + 16, y + 14, 32, 32}, th.text);
        g.text(x + 60, y + 14, 13, "Local Disk (C:)", th.text);
        g.text(x + 60, y + 34, 11.5f, fs::formatSize(total - freeB) + " used of " + fs::formatSize(total), th.textDim);
        float used = total > 0 ? (float)(total - freeB) / total : 0;
        Rect bar{x + 60, y + 62, w - 80, 8};
        g.rect(bar, th.dark ? rgb(0x3A3A3A) : rgb(0xE6E6E6), 4);
        g.rect({bar.x, bar.y, bar.w * used, bar.h}, th.accent, 4);
        if (ui.time - sizeT_ > 3 || sizeT_ < 0) {
            sizeT_ = ui.time;
            cachedSize_ = fs::dirSize(shell->root());
        }
        g.text(x + 60, y + 74, 11, "WinDroid files: " + fs::formatSize(cachedSize_), th.textDim);
        y += 100;
        pollCache(ui, false);
        Rect tr{x, y, w, 64};
        y = row(ui, x, y, w, IcGlyphTrash, "Temporary files",
                ci_.valid ? fs::formatSize(tempTotal()) + " of web cache, browser data and cookies" : "Web cache, browser data and cookies");
        if (ui.held(tr)) g.rect(tr, alpha(th.text, 0.05f), 6);
        drawIcon(g, IcGlyphChevronRight, {x + w - 32, tr.y + 25, 14, 14}, th.textDim);
        if (ui.clicked(tr)) page_ = 7;
        return y;
    }

    struct BtDevice {
        std::string address, name, kind;
        int bond = 0;
        bool connected = false;
        int battery = -1;
        int rssi = 0;
    };
    double btPoll_ = -10;
    bool btSupported_ = false, btOn_ = false, btScanning_ = false, btPerm_ = false;
    std::string btName_;
    std::vector<BtDevice> btDevices_;
    std::string toast_;
    double toastT_ = -10;
    double rtPoll_ = -10;
    double appsSync_ = -10;
    std::vector<std::string> rt_;
    int rtSeq_ = -1;

    static std::vector<std::string> split(const std::string& s, char sep) {
        std::vector<std::string> out;
        size_t i = 0;
        while (true) {
            size_t j = s.find(sep, i);
            out.push_back(s.substr(i, j == std::string::npos ? std::string::npos : j - i));
            if (j == std::string::npos) break;
            i = j + 1;
        }
        return out;
    }

    void showToast(const std::string& t) {
        if (t.empty()) return;
        toast_ = t;
        toastT_ = shell->now();
    }

    void pollBluetooth() {
        if (shell->now() - btPoll_ < 0.6) return;
        btPoll_ = shell->now();
        auto st = split(shell->sys("bt.state"), '\t');
        btSupported_ = st.size() >= 4 && st[0] == "1";
        btOn_ = st.size() >= 2 && st[1] == "1";
        btScanning_ = st.size() >= 3 && st[2] == "1";
        btPerm_ = st.size() >= 4 && st[3] == "1";
        btName_ = st.size() >= 5 ? st[4] : "";
        if (st.size() >= 6) showToast(st[5]);
        btDevices_.clear();
        for (auto& line : split(shell->sys("bt.devices"), '\n')) {
            auto f = split(line, '\t');
            if (f.size() < 7) continue;
            BtDevice d;
            d.address = f[0];
            d.name = f[1];
            d.kind = f[2];
            d.bond = atoi(f[3].c_str());
            d.connected = f[4] == "1";
            d.battery = atoi(f[5].c_str());
            d.rssi = atoi(f[6].c_str());
            btDevices_.push_back(d);
        }
        std::stable_sort(btDevices_.begin(), btDevices_.end(), [](const BtDevice& a, const BtDevice& b) {
            if (a.connected != b.connected) return a.connected;
            return false;
        });
    }

    static IconId kindIcon(const std::string& k) {
        if (k == "audio" || k == "headset") return IcGlyphVolume;
        if (k == "keyboard") return IcGlyphKeyboard;
        if (k == "gamepad") return IcGlyphGamepad;
        if (k == "computer") return IcPC;
        if (k == "watch") return IcClock;
        if (k == "mouse" || k == "input") return IcGlyphGrid;
        return IcGlyphBluetooth;
    }

    static std::string kindName(const std::string& k) {
        if (k == "audio") return "Audio";
        if (k == "headset") return "Headphones";
        if (k == "keyboard") return "Keyboard";
        if (k == "gamepad") return "Game controller";
        if (k == "mouse") return "Mouse";
        if (k == "input") return "Input device";
        if (k == "phone") return "Phone";
        if (k == "computer") return "Computer";
        if (k == "watch") return "Wearable";
        return "Other device";
    }

    float drawToast(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        if (toast_.empty() || shell->now() - toastT_ > 5) return y;
        Rect r{x, y, w, 40};
        g.rect(r, th.dark ? rgb(0x1F3A52) : rgb(0xDCEBFA), 6);
        g.textIn({r.x + 14, r.y, r.w - 28, r.h}, 12.5f, g.ellipsize(12.5f, toast_, r.w - 28), th.text);
        return y + 48;
    }

    float mouseSection(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        Config& cfg = shell->config();
        g.textBold(x, y, 13, "Mouse pointer", th.text);
        y += 26;
        float ty = y;
        y = row(ui, x, y, w, IcGlyphCursor, "Show the mouse pointer", "A Windows pointer follows your finger and stays where you last touched");
        bool on = cfg.cursor;
        if (ui.toggle({x + w - 64, ty + 22, 48, 20}, on)) {
            cfg.cursor = on;
            shell->saveConfig();
        }
        g.text(x + w - 104, ty + 23, 12, on ? "On" : "Off", th.text);
        if (!cfg.cursor) return y + 18;
        const char* sizes[] = {"1", "2", "3", "4"};
        ty = y;
        y = row(ui, x, y, w, IcGlyphPlus, "Size", "");
        for (int i = 0; i < 4; i++) {
            if (ui.button({x + w - 4 * 50 - 10 + i * 50, ty + 16, 44, 32}, sizes[i], cfg.cursorSize == i)) {
                cfg.cursorSize = i;
                shell->saveConfig();
            }
        }
        ty = y;
        y = row(ui, x, y, w, IcGlyphBrush, "Style", "");
        if (ui.button({x + w - 196, ty + 16, 88, 32}, "White", !cfg.cursorBlack)) {
            cfg.cursorBlack = false;
            shell->saveConfig();
        }
        if (ui.button({x + w - 102, ty + 16, 88, 32}, "Black", cfg.cursorBlack)) {
            cfg.cursorBlack = true;
            shell->saveConfig();
        }
        return y + 18;
    }

    float pageBluetooth(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        if (!shell->platform().sys) {
            y = mouseSection(ui, x, y, w);
            return row(ui, x, y, w, IcGlyphBluetooth, "Bluetooth", "Bluetooth is only available on Android");
        }
        y = mouseSection(ui, x, y, w);
        pollBluetooth();
        y = drawToast(ui, x, y, w);
        if (!btSupported_) return row(ui, x, y, w, IcGlyphBluetooth, "Bluetooth", "This device doesn't have Bluetooth");
        if (!btPerm_) {
            float ty = y;
            y = row(ui, x, y, w, IcGlyphLock, "Allow Bluetooth access", "WinDroid needs permission to find and connect to nearby devices", 72);
            if (ui.button({x + w - 116, ty + 20, 100, 32}, "Allow", true)) shell->sys("bt.permission");
            y += 10;
        }
        float ty = y;
        std::string desc = btOn_ ? (btName_.empty() ? "On" : "Discoverable as \"" + btName_ + "\"") : "Off";
        y = row(ui, x, y, w, IcGlyphBluetooth, "Bluetooth", desc, 72);
        bool on = btOn_;
        if (ui.toggle({x + w - 64, ty + 26, 48, 20}, on)) {
            shell->sys("bt.enable", on ? "1" : "0");
            btOn_ = on;
            btPoll_ = shell->now() + 1;
        }
        g.text(x + w - 104, ty + 27, 12, btOn_ ? "On" : "Off", th.text);
        if (btOn_) {
            ty = y;
            y = row(ui, x, y, w, IcGlyphPlus, "Add device", btScanning_ ? "Searching for devices..." : "Find headphones, controllers, keyboards and more");
            if (btScanning_) {
                float a = (float)shell->now() * 5.f;
                g.arc(x + w - 150, ty + 32, 8, a, a + 4.2f, 2, th.accent);
                if (ui.button({x + w - 116, ty + 16, 100, 32}, "Stop")) {
                    shell->sys("bt.scan", "0");
                    btPoll_ = -10;
                }
            } else if (ui.button({x + w - 116, ty + 16, 100, 32}, "Add device", true)) {
                shell->sys("bt.scan", "1");
                btPoll_ = shell->now() - 0.3;
            }
        }
        y += 14;

        std::vector<const BtDevice*> paired, found;
        for (auto& d : btDevices_) (d.bond == 1 ? paired : found).push_back(&d);
        if (btOn_ || !paired.empty()) {
            g.textBold(x, y, 13, "Your devices", th.text);
            y += 26;
            if (paired.empty()) y = row(ui, x, y, w, IcGlyphBluetooth, "No paired devices", "Tap Add device to pair one");
            for (auto* d : paired) {
                ty = y;
                std::string st = d->connected ? "Connected" : "Paired";
                if (d->battery >= 0) st += "  \xC2\xB7  " + std::to_string(d->battery) + "% battery";
                st = kindName(d->kind) + "  \xC2\xB7  " + st;
                y = row(ui, x, y, w, kindIcon(d->kind), d->name, st);
                if (d->connected) g.circle(x + 40, ty + 44, 4, rgb(0x6CCB5F));
                if (d->battery >= 0 && w > 460) drawIcon(g, IcGlyphBattery, {x + w - 160, ty + 24, 22, 16}, th.text, d->battery / 100.f);
                std::string addr = d->address;
                if (ui.button({x + w - 116, ty + 16, 100, 32}, "Remove")) {
                    shell->sys("bt.unpair", addr);
                    btPoll_ = shell->now() - 0.2;
                }
            }
            y += 14;
        }
        if (btOn_ && (btScanning_ || !found.empty())) {
            g.textBold(x, y, 13, "Available devices", th.text);
            y += 26;
            if (found.empty()) y = row(ui, x, y, w, IcGlyphSearch, "Looking for devices", "Make sure your device is turned on and in pairing mode");
            for (auto* d : found) {
                ty = y;
                std::string st = kindName(d->kind);
                if (d->rssi != 0) st += d->rssi > -60 ? "  \xC2\xB7  Strong signal" : (d->rssi > -80 ? "  \xC2\xB7  Good signal" : "  \xC2\xB7  Weak signal");
                y = row(ui, x, y, w, kindIcon(d->kind), d->name, st);
                std::string addr = d->address;
                if (d->bond == 2) {
                    g.text(x + w - 104, ty + 23, 12, "Pairing...", th.textDim);
                } else if (ui.button({x + w - 116, ty + 16, 100, 32}, "Pair", true)) {
                    shell->sys("bt.pair", addr);
                    showToast("Pairing with " + d->name + "...");
                }
            }
            y += 14;
        }
        g.textBold(x, y, 13, "More settings", th.text);
        y += 26;
        ty = y;
        y = row(ui, x, y, w, IcGlyphRename, "Device name", btName_.empty() ? "Unknown" : btName_);
        Shell* sh = shell;
        if (ui.button({x + w - 116, ty + 16, 100, 32}, "Rename", false, btPerm_)) {
            sh->prompt("Rename this device", "Bluetooth name:", btName_, [sh](const std::string& n) {
                if (!n.empty()) sh->sys("bt.rename", n);
            });
        }
        ty = y;
        y = row(ui, x, y, w, IcGlyphGamepad, "Game controllers", "Controllers work in WinDroid and in Browser games");
        ty = y;
        y = row(ui, x, y, w, IcGlyphExternal, "Android Bluetooth settings", "Connect audio devices and manage advanced options");
        if (ui.button({x + w - 116, ty + 16, 100, 32}, "Open")) shell->sys("bt.settings");
        return y;
    }

    void pollRuntime() {
        if (shell->now() - rtPoll_ < 0.4) return;
        rtPoll_ = shell->now();
        rt_ = split(shell->sys("rt.status"), '\t');
        while (rt_.size() < 12) rt_.push_back("");
        int seq = atoi(rt_[7].c_str());
        if (seq != rtSeq_) {
            if (rtSeq_ >= 0 && !rt_[5].empty()) showToast(rt_[5]);
            rtSeq_ = seq;
        }
    }

    float pageApps(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        Shell* sh = shell;
        y = drawToast(ui, x, y, w);
        g.textBold(x, y, 13, "Windows compatibility", th.text);
        y += 26;
        if (!shell->platform().sys) {
            y = row(ui, x, y, w, IcDialog, "Windows programs", "Running .exe files is only available on Android");
        } else {
            pollRuntime();
            bool box = rt_[0] == "1", inst = rt_[1] == "1";
            std::string state = rt_[2];
            int progress = atoi(rt_[3].c_str());
            float ty = y;
            if (!box) {
                y = row(ui, x, y, w, IcDialog, "proot is missing", "This build of WinDroid can't start the Windows runtime", 72);
            } else if (state == "downloading" || state == "extracting") {
                card(g, th, {x, y, w, 88});
                drawIcon(g, IcGlyphDown, {x + 18, y + 18, 20, 20}, th.text);
                long long done = atoll(rt_[6].c_str());
                std::string label = state == "downloading" ? "Downloading runtime" : "Installing runtime";
                g.text(x + 54, y + 16, 13, label, th.text);
                std::string sub = fs::formatSize(done) + (progress >= 0 ? "  \xC2\xB7  " + std::to_string(progress / 10) + "%" : "");
                g.text(x + 54, y + 36, 11.5f, sub, th.textDim);
                Rect bar{x + 54, y + 62, w - 190, 6};
                g.rect(bar, th.dark ? rgb(0x3A3A3A) : rgb(0xE6E6E6), 3);
                if (progress >= 0) g.rect({bar.x, bar.y, bar.w * progress / 1000.f, bar.h}, th.accent, 3);
                if (ui.button({x + w - 116, y + 28, 100, 32}, "Cancel")) sh->sys("rt.cancel");
                y += 92;
            } else if (!inst) {
                std::string sub = state == "failed" && !rt_[5].empty() ? "Last attempt failed: " + rt_[5] : "Download Box64 + Wine once (a few hundred MB) to open .exe files";
                y = row(ui, x, y, w, IcDialog, "Run Windows programs", sub, 72);
                if (ui.button({x + w - 116, ty + 20, 100, 32}, "Download", true)) sh->sys("rt.install", "");
                ty = y;
                y = row(ui, x, y, w, IcGlyphOpen, "Install from a file", "Use a windroid-runtime .tar.gz you already downloaded");
                if (ui.button({x + w - 116, ty + 16, 100, 32}, "Choose")) {
                    std::string def = shell->displayPath(fs::join(shell->userDir(), "Downloads/windroid-runtime-arm64.tar.gz"));
                    sh->prompt("Install runtime", "Path to the runtime package:", def, [sh](const std::string& p) {
                        if (!p.empty()) sh->sys("rt.install", sh->realPath(p, sh->root()));
                    });
                }
            } else {
                std::string ver = rt_[4].empty() ? "Installed" : "Installed  \xC2\xB7  " + rt_[4];
                y = row(ui, x, y, w, IcDialog, "Windows compatibility runtime", ver, 72);
                g.circle(x + 40, ty + 50, 4, rgb(0x6CCB5F));
                if (ui.button({x + w - 116, ty + 20, 100, 32}, "Remove")) sh->sys("rt.remove");
                if (rt_[11] != "1") {
                    ty = y;
                    y = row(ui, x, y, w, IcGlyphDown, "Update the runtime", "Adds 32-bit programs and setups. Installed Windows apps are kept");
                    if (ui.button({x + w - 116, ty + 16, 100, 32}, "Update", true)) sh->sys("rt.install", "");
                }
                ty = y;
                y = row(ui, x, y, w, IcGlyphGrid, "Windows configuration", "Windows version, libraries and graphics options (winecfg)");
                if (ui.button({x + w - 116, ty + 16, 100, 32}, "Open")) sh->runWindowsApp("winecfg");
                ty = y;
                y = row(ui, x, y, w, IcGlyphRestart, "Reset Windows settings", "Deletes the Wine prefix, including apps installed by Windows setups");
                if (ui.button({x + w - 116, ty + 16, 100, 32}, "Reset")) sh->sys("rt.reset");
            }
        }
        y += 14;
        g.textBold(x, y, 13, "Installed apps", th.text);
        y += 26;
        if (shell->now() - appsSync_ > 3) {
            appsSync_ = shell->now();
            syncWindowsApps(*shell);
        }
        auto progs = installedPrograms(*shell);
        if (progs.empty()) y = row(ui, x, y, w, IcGlyphGrid, "No Windows apps installed", "Open an .exe file and choose Install");
        for (auto& p : progs) {
            float ty = y;
            card(g, th, {x, y, w, 64});
            shell->drawFileIcon(p.target, IcDialog, {x + 16, y + 18, 28, 28}, th.text);
            g.text(x + 58, y + 14, 13, g.ellipsize(13, p.name, w - 260), th.text);
            std::string where = isWineTarget(p.target) ? "Installed by a Windows setup program" : shell->displayPath(p.target);
            g.text(x + 58, y + 34, 11.5f, g.ellipsize(11.5f, where, w - 260), th.textDim);
            y += 68;
            Shortcut sc = p;
            if (ui.button({x + w - 116, ty + 16, 100, 32}, "Uninstall")) {
                uninstallProgram(*sh, sc);
                if (!isWineTarget(sc.target)) showToast(sc.name + " was uninstalled");
            }
            if (ui.button({x + w - 222, ty + 16, 100, 32}, "Open", true)) sh->openFile(sc.path);
        }
        return y;
    }

    float pagePersonal(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        Config& cfg = shell->config();
        Rect prev{x, y, std::min(300.f, w), 170};
        g.pushClip(prev);
        shell->drawWallpaper(prev);
        g.popClip();
        g.stroke(prev, alpha(th.text, 0.15f), 0, 1);
        Rect mw{prev.x + prev.w * 0.18f, prev.y + prev.h * 0.16f, prev.w * 0.55f, prev.h * 0.5f};
        g.shadow(mw, 4, 8, th.shadow);
        g.rect(mw, th.mica, 4);
        g.rect({mw.x, mw.y, mw.w, 10}, th.mica, 4);
        g.rect({mw.x + 8, mw.y + 18, mw.w * 0.5f, 6}, alpha(th.text, 0.25f), 3);
        g.rect({mw.x + 8, mw.y + 30, mw.w * 0.3f, 14}, th.accent, 3);
        Rect tb{prev.x, prev.b() - 16, prev.w, 16};
        g.rect(tb, th.taskbar);
        for (int i = 0; i < 5; i++) g.rect({prev.cx() - 30 + i * 12, tb.y + 4, 8, 8}, i == 0 ? th.accent : alpha(th.text, 0.4f), 2);
        y += prev.h + 22;

        g.textBold(x, y, 13, "Choose your mode", th.text);
        y += 26;
        float ty = y;
        y = row(ui, x, y, w, IcGlyphMoon, "App and system theme", "Change the colors that appear in WinDroid");
        if (ui.button({x + w - 186, ty + 16, 84, 32}, "Light", !cfg.dark)) {
            cfg.dark = false;
            shell->applyConfig();
            shell->saveConfig();
        }
        if (ui.button({x + w - 96, ty + 16, 84, 32}, "Dark", cfg.dark)) {
            cfg.dark = true;
            shell->applyConfig();
            shell->saveConfig();
        }
        y += 14;

        g.textBold(x, y, 13, "Accent color", th.text);
        y += 26;
        card(g, th, {x, y, w, 64});
        for (int i = 0; i < 8; i++) {
            float cx = x + 36 + i * 46, cy = y + 32;
            if (cx > x + w - 20) break;
            Rect hit{cx - 20, cy - 20, 40, 40};
            if (cfg.accent == i) g.ring(cx, cy, 19, 2, th.text);
            g.circle(cx, cy, ui.held(hit) ? 13 : 15, rgb(kAccentColors[i]));
            if (ui.clicked(hit)) {
                cfg.accent = i;
                shell->applyConfig();
                shell->saveConfig();
            }
        }
        y += 82;

        g.textBold(x, y, 13, "Background", th.text);
        y += 26;
        float tw = 104, tht = 66;
        int cols = std::max(1, (int)((w - 24) / (tw + 10)));
        int rows = (5 + cols - 1) / cols;
        card(g, th, {x, y, w, rows * (tht + 10) + 22});
        for (int i = 0; i < 5; i++) {
            Rect t{x + 14 + (i % cols) * (tw + 10), y + 12 + (i / cols) * (tht + 10), tw, tht};
            g.pushClip(t);
            shell->drawWallpaper(t, i);
            g.popClip();
            if (cfg.wallpaper == i) g.stroke(t.inset(-3), th.accent, 4, 2.5f);
            if (ui.held(t)) g.rect(t, rgb(0x000000, 0.15f));
            if (ui.clicked(t)) {
                cfg.wallpaper = i;
                shell->saveConfig();
            }
        }
        y += rows * (tht + 10) + 36;

        g.textBold(x, y, 13, "Taskbar", th.text);
        y += 26;
        ty = y;
        y = row(ui, x, y, w, IcGlyphGrid, "Taskbar alignment", "");
        if (ui.button({x + w - 186, ty + 16, 84, 32}, "Center", !cfg.taskbarLeft)) {
            cfg.taskbarLeft = false;
            shell->saveConfig();
        }
        if (ui.button({x + w - 96, ty + 16, 84, 32}, "Left", cfg.taskbarLeft)) {
            cfg.taskbarLeft = true;
            shell->saveConfig();
        }
        return y;
    }

    struct CacheSite {
        std::string host;
        long long bytes = 0;
        int count = 0;
        long long ago = 0;
    };
    struct CacheKind {
        std::string id;
        long long bytes = 0;
        int count = 0;
    };
    struct CacheInfo {
        bool valid = false;
        bool enabled = true;
        int mode = 0;
        int limitMb = 256;
        bool online = true;
        bool ready = false;
        long long bytes = 0;
        long long entries = 0;
        long long hits = 0, misses = 0, revalidated = 0, fallback = 0, saved = 0;
        long long engine = -1, site = -1, memHits = 0, memBytes = 0;
        std::vector<CacheKind> kinds;
        std::vector<CacheSite> sites;
    };
    CacheInfo ci_;
    double cachePoll_ = -10;
    bool selWeb_ = true, selEngine_ = true, selSite_ = false;
    bool sitesAll_ = false;
    std::string armed_;
    double armedT_ = -10;
    double doneT_ = -10;
    std::string doneMsg_;

    static long long toLL(const std::string& s) { return atoll(s.c_str()); }

    long long tempTotal() const {
        return ci_.bytes + std::max(0LL, ci_.engine) + std::max(0LL, ci_.site);
    }

    void pollCache(Ui& ui, bool fast) {
        if (ui.time - cachePoll_ < (fast ? 0.8 : 3.0)) return;
        cachePoll_ = ui.time;
        std::string out = shell->sys("cache.stats");
        if (out.empty()) return;
        CacheInfo n;
        for (auto& line : split(out, '\n')) {
            auto f = split(line, '\t');
            if (f.empty()) continue;
            if (f[0] == "S" && f.size() >= 18) {
                n.valid = true;
                n.enabled = f[1] == "1";
                n.mode = atoi(f[2].c_str());
                n.limitMb = atoi(f[3].c_str());
                n.online = f[4] == "1";
                n.ready = f[5] == "1";
                n.bytes = toLL(f[6]);
                n.entries = toLL(f[7]);
                n.hits = toLL(f[8]);
                n.misses = toLL(f[9]);
                n.revalidated = toLL(f[10]);
                n.fallback = toLL(f[11]);
                n.saved = toLL(f[12]);
                n.engine = toLL(f[13]);
                n.site = toLL(f[14]);
                n.memHits = toLL(f[15]);
                n.memBytes = toLL(f[16]);
            } else if (f[0] == "K" && f.size() >= 4) {
                n.kinds.push_back({f[1], toLL(f[2]), atoi(f[3].c_str())});
            } else if (f[0] == "H" && f.size() >= 5) {
                CacheSite site;
                site.host = f[1].empty() ? "(unknown)" : f[1];
                site.bytes = toLL(f[2]);
                site.count = atoi(f[3].c_str());
                site.ago = toLL(f[4]);
                n.sites.push_back(site);
            }
        }
        if (n.valid) ci_ = n;
    }

    void refreshSoon() { cachePoll_ = -10; }

    static std::string kindLabel(const std::string& k) {
        if (k == "image") return "Images";
        if (k == "script") return "Scripts";
        if (k == "style") return "Style sheets";
        if (k == "font") return "Fonts";
        if (k == "media") return "Audio";
        return "Game and app data";
    }

    static IconId kindIconOf(const std::string& k) {
        if (k == "image") return IcImage;
        if (k == "script") return IcTerminal;
        if (k == "style") return IcGlyphBrush;
        if (k == "font") return IcGlyphKeyboard;
        if (k == "media") return IcGlyphVolume;
        return IcGlyphGamepad;
    }

    static Color kindColor(const std::string& k, const Theme& th) {
        if (k == "image") return th.accent;
        if (k == "script") return rgb(0xCA5010);
        if (k == "style") return rgb(0x8764B8);
        if (k == "font") return rgb(0x038387);
        if (k == "media") return rgb(0xE3008C);
        return rgb(0x107C10);
    }

    static std::string ago(long long s) {
        if (s < 60) return "just now";
        if (s < 3600) return std::to_string(s / 60) + " min ago";
        if (s < 86400) return std::to_string(s / 3600) + " h ago";
        return std::to_string(s / 86400) + " days ago";
    }

    bool checkbox(Ui& ui, const Rect& r, bool& v) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        Rect b{r.x, r.cy() - 10, 20, 20};
        bool c = ui.clicked(r);
        if (c) v = !v;
        if (v) {
            g.rect(b, ui.held(r) ? darken(th.accent, 0.15f) : th.accent, 4);
            g.line(b.x + 5, b.cy() + 0.5f, b.x + 8.5f, b.cy() + 4, 1.8f, th.accentText);
            g.line(b.x + 8.5f, b.cy() + 4, b.x + 15, b.cy() - 4, 1.8f, th.accentText);
        } else {
            g.rect(b, th.dark ? rgb(0x2A2A2A) : rgb(0xFFFFFF), 4);
            g.stroke(b, th.textDim, 4, 1);
        }
        return c;
    }

    float statTile(Gfx& g, const Theme& th, const Rect& r, const std::string& value, const std::string& label) {
        g.rect(r, th.dark ? rgb(0x323232) : rgb(0xF6F6F6), 6);
        g.textBold(r.x + 14, r.y + 12, 18, g.ellipsize(18, value, r.w - 24), th.text);
        g.text(r.x + 14, r.y + 42, 11.5f, g.ellipsize(11.5f, label, r.w - 24), th.textDim);
        return r.b();
    }

    float pageTemp(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        pollCache(ui, true);
        const CacheInfo& c = ci_;
        long long engine = std::max(0LL, c.engine), site = std::max(0LL, c.site);
        long long all = c.bytes + engine + site;
        Color cWeb = th.accent, cEngine = rgb(0x8764B8), cSite = rgb(0xCA5010);
        Color track = th.dark ? rgb(0x3A3A3A) : rgb(0xE6E6E6);

        card(g, th, {x, y, w, 132});
        drawIcon(g, IcGlyphTrash, {x + 18, y + 18, 28, 28}, th.text);
        g.textBold(x + 60, y + 14, 22, c.valid ? fs::formatSize(all) : "Calculating...", th.text);
        g.text(x + 60, y + 44, 11.5f, "Temporary files used by the Browser and websites", th.textDim);
        Rect bar{x + 20, y + 72, w - 40, 10};
        g.rect(bar, track, 5);
        if (all > 0) {
            float bx = bar.x;
            long long parts[] = {c.bytes, engine, site};
            Color cols[] = {cWeb, cEngine, cSite};
            for (int i = 0; i < 3; i++) {
                float pw = bar.w * (float)parts[i] / (float)all;
                if (pw < 0.5f) continue;
                g.rect({bx, bar.y, pw, bar.h}, cols[i], i == 0 || bx + pw >= bar.r() - 0.5f ? 5 : 0);
                bx += pw;
            }
        }
        const char* legend[] = {"Smart web cache", "Browser engine cache", "Cookies and site data"};
        long long legendV[] = {c.bytes, c.engine, c.site};
        Color legendC[] = {cWeb, cEngine, cSite};
        float lx = x + 20, ly = y + 96;
        for (int i = 0; i < 3; i++) {
            std::string t = std::string(legend[i]) + "  " + (legendV[i] < 0 ? "..." : fs::formatSize(legendV[i]));
            float tw = g.textWidth(11.5f, t) + 30;
            if (lx + tw > x + w - 10 && lx > x + 20) {
                lx = x + 20;
                ly += 18;
            }
            g.circle(lx + 5, ly + 8, 5, legendC[i]);
            g.text(lx + 16, ly, 11.5f, t, th.textDim);
            lx += tw;
        }
        y += 140 + std::max(0.f, ly - (y + 96));
        if (!c.online || c.mode == 2) {
            card(g, th, {x, y, w, 48});
            g.rect({x, y + 8, 3, 32}, rgb(0xCA5010), 1.5f);
            drawIcon(g, IcGlyphWifi, {x + 18, y + 14, 20, 20}, th.text);
            g.textIn({x + 54, y, w - 70, 48}, 12.5f,
                     c.mode == 2 ? "Offline mode is on: pages only load from saved copies" : "You're offline: saved copies of pages and files are being used",
                     th.text);
            y += 56;
        }

        y += 10;
        g.textBold(x, y, 13, "Smart web cache", th.text);
        y += 26;
        float ty = y;
        y = row(ui, x, y, w, IcBrowser, "Smart web cache",
                "Keep images, scripts, fonts, audio and game files so pages load faster and work offline");
        bool en = c.enabled;
        if (ui.toggle({x + w - 64, ty + 22, 48, 20}, en)) {
            ci_.enabled = en;
            shell->sys("cache.enable", en ? "1" : "0");
            refreshSoon();
        }
        g.text(x + w - 104, ty + 23, 12, en ? "On" : "Off", th.text);

        int limits[] = {64, 128, 256, 512, 1024};
        const char* limitL[] = {"64 MB", "128 MB", "256 MB", "512 MB", "1 GB"};
        bool narrow = w < 560;
        float bw = narrow ? 54 : 66;
        float lh = narrow ? 104 : 72;
        ty = y;
        y = row(ui, x, y, w, IcDrive, "Maximum size", "Oldest files are removed first when the cache is full", lh);
        float bx = x + w - 5 * (bw + 6) - 10;
        float by = narrow ? ty + 62 : ty + 20;
        if (narrow) bx = x + 54;
        for (int i = 0; i < 5; i++) {
            Rect b{bx + i * (bw + 6), by, bw, 30};
            if (ui.button(b, limitL[i], c.limitMb == limits[i])) {
                ci_.limitMb = limits[i];
                shell->sys("cache.limit", std::to_string(limits[i]));
                refreshSoon();
            }
        }
        if (c.limitMb > 0) {
            float used = std::min(1.f, (float)c.bytes / (float)(c.limitMb * 1024LL * 1024LL));
            Rect ub{x + 54, ty + lh - 12, std::min(w * 0.45f, 220.f), 4};
            if (!narrow) {
                g.rect(ub, track, 2);
                g.rect({ub.x, ub.y, ub.w * used, ub.h}, th.accent, 2);
            }
        }

        const char* modeL[] = {"Normal", "Prefer saved", "Offline"};
        const char* modeD[] = {"Check websites for updates and save new files",
                               "Use saved copies first, even if they're old (saves data)",
                               "Never use the network: only saved pages and files load"};
        int md = std::max(0, std::min(2, c.mode));
        float mbw = narrow ? 86 : 100;
        lh = narrow ? 104 : 72;
        ty = y;
        y = row(ui, x, y, w, IcGlyphGlobe, "Loading mode", modeD[md], lh);
        bx = narrow ? x + 54 : x + w - 3 * (mbw + 6) - 10;
        by = narrow ? ty + 62 : ty + 20;
        for (int i = 0; i < 3; i++) {
            if (ui.button({bx + i * (mbw + 6), by, mbw, 30}, modeL[i], md == i)) {
                ci_.mode = i;
                shell->sys("cache.mode", std::to_string(i));
                refreshSoon();
            }
        }

        y += 14;
        g.textBold(x, y, 13, "Performance", th.text);
        y += 26;
        long long served = c.hits + c.revalidated + c.fallback;
        long long req = served + c.misses;
        int rate = req > 0 ? (int)(served * 100 / req) : 0;
        std::string tiles[4][2] = {
            {std::to_string(rate) + "%", "Hit rate"},
            {std::to_string(served), "Loaded from cache"},
            {fs::formatSize(c.saved), "Data saved"},
            {std::to_string(c.entries) + " files", fs::formatSize(c.memBytes) + " in fast memory"},
        };
        int cols = w < 520 ? 2 : 4;
        int rowsN = 4 / cols;
        float tw = (w - 32 - (cols - 1) * 8) / cols;
        float ch = rowsN * 70.f + (rowsN - 1) * 8 + 32 + 36;
        card(g, th, {x, y, w, ch});
        for (int i = 0; i < 4; i++) {
            int cx = i % cols, cy = i / cols;
            statTile(g, th, {x + 16 + cx * (tw + 8), y + 16 + cy * 78.f, tw, 70}, tiles[i][0], tiles[i][1]);
        }
        float sy = y + 16 + rowsN * 78.f;
        std::string detail = std::to_string(c.hits) + " fresh  ·  " + std::to_string(c.revalidated) + " checked  ·  " +
                             std::to_string(c.fallback) + " offline  ·  " + std::to_string(c.misses) + " downloaded";
        g.text(x + 18, sy + 6, 11.5f, g.ellipsize(11.5f, detail, w - 140), th.textDim);
        if (ui.flatButton({x + w - 110, sy, 94, 28}, "Reset", 12)) {
            shell->sys("cache.resetstats");
            refreshSoon();
        }
        y += ch + 14;

        g.textBold(x, y, 13, "What's saved", th.text);
        y += 26;
        long long maxKind = 1;
        for (auto& k : c.kinds) maxKind = std::max(maxKind, k.bytes);
        float kh = c.kinds.size() * 52.f + 12;
        card(g, th, {x, y, w, kh});
        for (size_t i = 0; i < c.kinds.size(); i++) {
            const CacheKind& k = c.kinds[i];
            float ry = y + 6 + i * 52.f;
            drawIcon(g, kindIconOf(k.id), {x + 18, ry + 15, 20, 20}, th.text);
            g.text(x + 54, ry + 8, 13, kindLabel(k.id), th.text);
            g.text(x + 54, ry + 28, 11, std::to_string(k.count) + (k.count == 1 ? " file" : " files"), th.textDim);
            float barX = x + std::min(220.f, w * 0.38f), barW = w - (barX - x) - 170;
            if (barW > 30) {
                g.rect({barX, ry + 23, barW, 6}, track, 3);
                g.rect({barX, ry + 23, barW * (float)k.bytes / (float)maxKind, 6}, kindColor(k.id, th), 3);
            }
            g.textIn({x + w - 160, ry, 100, 52}, 12, fs::formatSize(k.bytes), th.text, AlignRight);
            std::string key = "kind:" + k.id;
            bool armed = armed_ == key && ui.time - armedT_ < 3;
            if (k.count > 0 && toolButton(ui, {x + w - 50, ry + 9, 34, 34}, IcGlyphTrash, "", false, armed)) {
                if (armed) {
                    shell->sys("cache.clearkind", k.id);
                    armed_.clear();
                    refreshSoon();
                } else {
                    armed_ = key;
                    armedT_ = ui.time;
                }
            }
            if (i + 1 < c.kinds.size()) g.rect({x + 54, ry + 51, w - 70, 1}, th.dark ? rgb(0x1D1D1D) : rgb(0xEDEDED));
        }
        y += kh + 14;

        g.textBold(x, y, 13, "Remove temporary files", th.text);
        y += 26;
        struct Pick {
            bool* v;
            const char* name;
            const char* desc;
            long long size;
            Color col;
        } picks[] = {
            {&selWeb_, "Smart web cache", "Saved images, scripts, fonts, audio and game files", c.bytes, cWeb},
            {&selEngine_, "Browser engine cache", "Pages and files cached by the Chromium engine", c.engine, cEngine},
            {&selSite_, "Cookies and site data", "Signs you out of websites and erases saved game progress", c.site, cSite},
        };
        float ph = 3 * 60.f + 64;
        card(g, th, {x, y, w, ph});
        long long chosen = 0;
        for (int i = 0; i < 3; i++) {
            float ry = y + 6 + i * 60.f;
            Rect hit{x + 6, ry, w - 12, 56};
            if (ui.held(hit)) g.rect(hit, th.press, 5);
            checkbox(ui, {x + 16, ry, w - 28, 56}, *picks[i].v);
            g.circle(x + 58, ry + 17, 4, picks[i].col);
            g.text(x + 70, ry + 9, 13, picks[i].name, th.text);
            g.text(x + 54, ry + 30, 11, g.ellipsize(11, picks[i].desc, w - 200), th.textDim);
            g.textIn({x + w - 130, ry, 110, 56}, 12, picks[i].size < 0 ? "..." : fs::formatSize(picks[i].size), th.text, AlignRight);
            if (*picks[i].v) chosen += std::max(0LL, picks[i].size);
        }
        float rby = y + 6 + 3 * 60.f + 10;
        bool any = selWeb_ || selEngine_ || selSite_;
        std::string label = any ? "Remove files (" + fs::formatSize(chosen) + ")" : "Remove files";
        float rbw = g.textWidth(13, label) + 32;
        if (ui.button({x + 16, rby, rbw, 34}, label, true, any)) {
            if (selWeb_) shell->sys("cache.clear");
            if (selEngine_) shell->sys("cache.clearengine");
            if (selSite_) shell->sys("cache.clearsitedata");
            doneMsg_ = fs::formatSize(chosen) + " removed";
            doneT_ = ui.time;
            refreshSoon();
            shell->playSound("notify");
        }
        if (ui.time - doneT_ < 4) g.textIn({x + 28 + rbw, rby, w - rbw - 44, 34}, 12, doneMsg_, th.textDim);
        y += ph + 14;

        g.textBold(x, y, 13, "Sites using the cache", th.text);
        y += 26;
        if (c.sites.empty()) {
            card(g, th, {x, y, w, 56});
            g.textIn({x + 18, y, w - 36, 56}, 12.5f, c.ready ? "No websites have saved files yet" : "Loading the cache...", th.textDim);
            return y + 60;
        }
        size_t shown = sitesAll_ ? c.sites.size() : std::min<size_t>(8, c.sites.size());
        bool more = c.sites.size() > 8;
        float sh = shown * 56.f + 12 + (more ? 40 : 0);
        card(g, th, {x, y, w, sh});
        for (size_t i = 0; i < shown; i++) {
            const CacheSite& s = c.sites[i];
            float ry = y + 6 + i * 56.f;
            drawIcon(g, IcGlyphGlobe, {x + 18, ry + 18, 20, 20}, th.text);
            g.text(x + 54, ry + 10, 13, g.ellipsize(13, s.host, w - 230), th.text);
            g.text(x + 54, ry + 30, 11, std::to_string(s.count) + (s.count == 1 ? " file" : " files") + "  ·  used " + ago(s.ago),
                   th.textDim);
            g.textIn({x + w - 160, ry, 100, 56}, 12, fs::formatSize(s.bytes), th.text, AlignRight);
            std::string key = "site:" + s.host;
            bool armed = armed_ == key && ui.time - armedT_ < 3;
            if (toolButton(ui, {x + w - 50, ry + 11, 34, 34}, IcGlyphTrash, "", false, armed)) {
                if (armed) {
                    shell->sys("cache.clearsite", s.host);
                    armed_.clear();
                    refreshSoon();
                } else {
                    armed_ = key;
                    armedT_ = ui.time;
                }
            }
            if (i + 1 < shown) g.rect({x + 54, ry + 55, w - 70, 1}, th.dark ? rgb(0x1D1D1D) : rgb(0xEDEDED));
        }
        if (more && ui.flatButton({x + 16, y + sh - 42, 140, 32}, sitesAll_ ? "Show less" : "Show all " + std::to_string(c.sites.size()), 12.5f))
            sitesAll_ = !sitesAll_;
        y += sh;
        g.text(x, y + 10, 11, "Tap the trash icon twice to remove", th.textDim);
        return y + 30;
    }

    float pageAccounts(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        Config& cfg = shell->config();
        card(g, th, {x, y, w, 120});
        drawIcon(g, IcUser, {x + 20, y + 20, 80, 80}, th.text);
        g.textBold(x + 118, y + 26, 20, g.ellipsize(20, cfg.user, w - 140), th.text);
        g.text(x + 118, y + 58, 12, "Local account", th.textDim);
        g.text(x + 118, y + 76, 12, "Administrator", th.textDim);
        y += 128;
        float ty = y;
        y = row(ui, x, y, w, IcGlyphRename, "Your name", "Shown on the Start menu and the sign-in screen");
        Shell* sh = shell;
        if (ui.button({x + w - 136, ty + 16, 120, 32}, "Change name")) {
            sh->prompt("Change name", "Your name:", cfg.user, [sh](const std::string& n) {
                if (n.empty()) return;
                sh->config().user = n;
                sh->saveConfig();
            });
        }
        ty = y;
        y = row(ui, x, y, w, IcGlyphLock, "Lock screen", "Lock WinDroid now");
        if (ui.button({x + w - 136, ty + 16, 120, 32}, "Lock")) shell->lock();
        return y;
    }

    float pageTime(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        time_t t = time(nullptr);
        struct tm lt;
        localtime_r(&t, &lt);
        char buf[64];
        strftime(buf, sizeof buf, "%H:%M:%S", &lt);
        card(g, th, {x, y, w, 100});
        g.textBold(x + 20, y + 16, 36, buf, th.text);
        strftime(buf, sizeof buf, "%A, %d %B %Y", &lt);
        g.text(x + 22, y + 66, 13, buf, th.textDim);
        y += 108;
        y = row(ui, x, y, w, IcClock, "Time zone", lt.tm_zone ? std::string(lt.tm_zone) : "Device default");
        y = row(ui, x, y, w, IcGlyphSearch, "Language", "English (United States)");
        y = row(ui, x, y, w, IcGlyphGrid, "Formats", "24-hour clock, dd/mm/yyyy");
        return y;
    }

    float pageAbout(Ui& ui, float x, float y, float w) {
        Gfx& g = *ui.g;
        const Theme& th = *ui.th;
        const Platform& p = shell->platform();
        if (glInfo_.empty()) {
            const char* r = (const char*)glGetString(GL_RENDERER);
            const char* v = (const char*)glGetString(GL_VERSION);
            glInfo_ = std::string(r ? r : "Unknown GPU") + (v ? std::string(" (") + v + ")" : "");
        }
        long cores = sysconf(_SC_NPROCESSORS_ONLN);
        long long memKb = 0;
        FILE* f = fopen("/proc/meminfo", "r");
        if (f) {
            char line[256];
            while (fgets(line, sizeof line, f))
                if (sscanf(line, "MemTotal: %lld kB", &memKb) == 1) break;
            fclose(f);
        }
        card(g, th, {x, y, w, 76});
        drawIcon(g, IcLogo, {x + 18, y + 16, 44, 44}, th.text);
        g.textBold(x + 76, y + 16, 15, p.manufacturer + " " + p.model, th.text);
        g.text(x + 76, y + 42, 12, "WinDroid 11 Home", th.textDim);
        y += 92;
        g.textBold(x, y, 13, "Device specifications", th.text);
        y += 26;
        std::vector<std::pair<std::string, std::string>> rows = {
            {"Device name", p.model},
            {"Processor", std::to_string(cores) + " cores"},
            {"Installed RAM", memKb > 0 ? fs::formatSize(memKb * 1024) : "Unknown"},
            {"System type", "64-bit operating system, ARM-based (" + p.abi + ")"},
            {"Graphics", glInfo_},
            {"Display", std::to_string(ui.g->pixelWidth()) + " x " + std::to_string(ui.g->pixelHeight()) + " px"},
        };
        float h = rows.size() * 30.f + 16;
        card(g, th, {x, y, w, h});
        for (size_t i = 0; i < rows.size(); i++) {
            float ry = y + 8 + i * 30.f;
            g.textIn({x + 18, ry, 140, 30}, 12.5f, rows[i].first, th.textDim);
            g.textIn({x + 170, ry, w - 186, 30}, 12.5f, g.ellipsize(12.5f, rows[i].second, w - 186), th.text);
        }
        y += h + 16;
        g.textBold(x, y, 13, "Windows specifications", th.text);
        y += 26;
        std::vector<std::pair<std::string, std::string>> rows2 = {
            {"Edition", "WinDroid 11 Home"},
            {"Version", "24H2"},
            {"Android", p.osVersion.empty() ? "Unknown" : "Android " + p.osVersion},
            {"Engine", "Native C++ / OpenGL ES 2.0"},
        };
        h = rows2.size() * 30.f + 16;
        card(g, th, {x, y, w, h});
        for (size_t i = 0; i < rows2.size(); i++) {
            float ry = y + 8 + i * 30.f;
            g.textIn({x + 18, ry, 140, 30}, 12.5f, rows2[i].first, th.textDim);
            g.textIn({x + 170, ry, w - 186, 30}, 12.5f, rows2[i].second, th.text);
        }
        y += h;
        return y;
    }
};

std::unique_ptr<AppWindow> makeSettings(Shell&, const std::string& arg) { return std::make_unique<SettingsWindow>(arg); }

}
