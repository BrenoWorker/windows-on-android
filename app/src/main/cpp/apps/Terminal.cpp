#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <memory>
#include <sstream>

#include "../core/Pty.h"
#include "../core/Vt.h"
#include "Apps.h"
#include "Common.h"
#include "TermGlyphs.h"

namespace wd {

namespace {

const Color kBg = rgb(0x0C0C0C);
const Color kFg = rgb(0xCCCCCC);
const Color kRed = rgb(0xE74856);
const Color kYellow = rgb(0xF9F1A5);
const Color kGray = rgb(0x767676);
const Color kCyan = rgb(0x61D6D6);
const Color kGreen = rgb(0x16C60C);
const Color kBlue = rgb(0x3B78FF);
const Color kWhite = rgb(0xF2F2F2);

enum Profile { ProfilePowerShell = 0, ProfileCmd = 1, ProfileLinux = 2 };

struct Seg {
    std::string t;
    Color c;
};

using Rich = std::vector<Seg>;

std::vector<std::string> splitArgs(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    char quote = 0;
    bool any = false;
    for (char ch : s) {
        if (quote) {
            if (ch == quote)
                quote = 0;
            else
                cur += ch;
            continue;
        }
        if (ch == '"' || ch == '\'') {
            quote = ch;
            any = true;
            continue;
        }
        if (ch == ' ') {
            if (!cur.empty() || any) out.push_back(cur);
            cur.clear();
            any = false;
        } else {
            cur += ch;
        }
    }
    if (!cur.empty() || any) out.push_back(cur);
    return out;
}

std::string padLeft(const std::string& s, size_t n) {
    size_t len = utf8Length(s);
    return len >= n ? s : std::string(n - len, ' ') + s;
}

std::string padRight(const std::string& s, size_t n) {
    size_t len = utf8Length(s);
    return len >= n ? s : s + std::string(n - len, ' ');
}

Rich highlight(const std::string& line) {
    Rich out;
    size_t i = 0;
    bool first = true;
    while (i < line.size()) {
        if (line[i] == ' ') {
            size_t j = i;
            while (j < line.size() && line[j] == ' ') j++;
            out.push_back({line.substr(i, j - i), kFg});
            i = j;
            continue;
        }
        if (line[i] == '"' || line[i] == '\'') {
            char q = line[i];
            size_t j = line.find(q, i + 1);
            j = j == std::string::npos ? line.size() : j + 1;
            out.push_back({line.substr(i, j - i), kCyan});
            i = j;
            first = false;
            continue;
        }
        size_t j = line.find(' ', i);
        if (j == std::string::npos) j = line.size();
        std::string tok = line.substr(i, j - i);
        Color c = kFg;
        if (first)
            c = kYellow;
        else if (tok[0] == '-')
            c = kGray;
        else if (tok[0] == '$')
            c = kGreen;
        out.push_back({tok, c});
        first = false;
        i = j;
    }
    return out;
}

}

class TerminalWindow : public AppWindow {
public:
    TerminalWindow(Shell& s, const std::string& arg) {
        prefW = 720;
        prefH = 430;
        minW = 360;
        minH = 220;
        titleH = 40;
        darkChrome = true;
        startDir_ = (!arg.empty() && fs::isDir(arg)) ? arg : s.userDir();
        addTab(ProfilePowerShell, startDir_, s);
    }

    bool wantsText() const override { return true; }
    bool customTitle() const override { return true; }
    Color titleColor(const Theme&, bool focused) const override { return focused ? rgb(0x1F1F1F) : rgb(0x2B2B2B); }

    bool titleHit(const Rect& bar, float x, float y) override {
        Layout L = layout(bar);
        if (L.v.contains(x, y) || L.plus.contains(x, y)) return true;
        for (auto& t : L.tabs)
            if (t.contains(x, y)) return true;
        return false;
    }

    void drawTitle(Ui& ui, const Rect& bar, bool focused) override {
        Gfx& g = *ui.g;
        Layout L = layout(bar);
        int closeIdx = -1;
        for (size_t i = 0; i < tabs_.size(); i++) {
            Rect t = L.tabs[i];
            bool active = (int)i == cur_;
            if (active) {
                g.rect(t, kBg, 7);
                g.rect({t.x, t.b() - 8, t.w, 8}, kBg);
            } else if (ui.held(t)) {
                g.rect(t, rgb(0xFFFFFF, 0.08f), 7);
            }
            drawProfileIcon(g, tabs_[i]->profile, {t.x + 10, t.cy() - 8, 16, 16});
            float textW = t.w - 34 - (t.w > 100 ? 26 : 0);
            Color tc = active ? kWhite : rgb(0xB5B5B5);
            if (!focused) tc = alpha(tc, 0.75f);
            g.textIn({t.x + 34, t.y, textW, t.h}, 12, g.ellipsize(12, tabTitle(*tabs_[i]), textW), tc);
            if (t.w > 100) {
                Rect x{t.r() - 28, t.cy() - 11, 22, 22};
                if (ui.held(x)) g.rect(x, rgb(0xFFFFFF, 0.12f), 4);
                g.line(x.cx() - 4, x.cy() - 4, x.cx() + 4, x.cy() + 4, 1.1f, tc);
                g.line(x.cx() + 4, x.cy() - 4, x.cx() - 4, x.cy() + 4, 1.1f, tc);
                if (ui.clicked(x)) closeIdx = (int)i;
                else if (ui.clicked(t)) cur_ = (int)i;
            } else if (ui.clicked(t)) {
                cur_ = (int)i;
            }
        }
        if (ui.held(L.plus)) g.rect(L.plus, rgb(0xFFFFFF, 0.1f), 5);
        drawIcon(g, IcGlyphPlus, L.plus.centered(12, 12), kWhite);
        if (ui.held(L.v) || menuOpen_) g.rect(L.v, rgb(0xFFFFFF, 0.1f), 5);
        drawIcon(g, IcGlyphDown, L.v.centered(12, 12), kWhite);
        if (ui.clicked(L.plus)) addTab(ProfilePowerShell, curSession().cwd, *shell);
        if (ui.clicked(L.v)) {
            menuOpen_ = !menuOpen_;
            menuX_ = L.v.x;
        }
        if (closeIdx >= 0) closeTab(closeIdx);
    }

    void draw(Ui& ui, const Rect& c) override {
        Gfx& g = *ui.g;
        if (tabs_.empty()) return;
        g.rect(c, kBg);
        if (ui.hovering(c)) ui.cursor = CursorText;
        for (auto& t : tabs_)
            if (t->profile == ProfileLinux) pump(*t);
        for (int i = (int)tabs_.size() - 1; i >= 0; i--)
            if (tabs_[(size_t)i]->closeMe) {
                bool last = tabs_.size() == 1;
                closeTab(i);
                if (last) return;
            }
        if (tabs_.empty()) return;
        if (curSession().profile == ProfileLinux) {
            Session& ls = curSession();
            title = tabTitle(ls);
            drawLinux(ui, c, ls);
            if (menuOpen_) drawMenu(ui, c);
            return;
        }
        if (ui.focus && !menuOpen_) handleInput(ui, curSession());
        if (tabs_.empty()) return;
        Session& s = curSession();
        int mono = shell->monoFont();
        title = tabTitle(s);

        float size = 13;
        float cw = std::max(1.f, g.textWidth(size, "M", mono));
        float lh = g.lineHeight(size, mono) * 1.18f;
        Rect area = c.inset(10, 6);
        int cols = std::max(10, (int)((area.w - 8) / cw));

        std::vector<Rich> rows;
        for (auto& l : s.out) wrap(l, cols, rows);
        Rich curLine = prompt(s);
        size_t promptLen = 0;
        for (auto& sg : curLine) promptLen += utf8Length(sg.t);
        Rich hl = s.profile == ProfilePowerShell ? highlight(s.input.text) : Rich{{s.input.text, kFg}};
        curLine.insert(curLine.end(), hl.begin(), hl.end());
        size_t curStart = rows.size();
        wrap(curLine, cols, rows);

        float contentH = rows.size() * lh;
        float maxScroll = std::max(0.f, contentH - area.h);
        if (!menuOpen_ && ui.dragging(c)) {
            s.scroll -= ui.dy();
            s.stick = false;
        }
        if (s.stick) s.scroll = maxScroll;
        s.scroll = clampf(s.scroll, 0, maxScroll);
        if (s.scroll >= maxScroll - 1) s.stick = true;
        if (!menuOpen_ && ui.clicked(c)) ui.requestKeyboard = true;

        g.pushClip(c);
        for (size_t r = 0; r < rows.size(); r++) {
            float y = area.y + r * lh - s.scroll;
            if (y + lh < c.y || y > c.b()) continue;
            float x = area.x;
            for (auto& sg : rows[r]) {
                g.text(x, y, size, sg.t, sg.c, mono);
                x += utf8Length(sg.t) * cw;
            }
        }
        size_t caretChars = promptLen + utf8Length(s.input.text.substr(0, s.input.caret));
        size_t row = curStart + caretChars / (size_t)cols;
        size_t col = caretChars % (size_t)cols;
        float blink = std::fmod(ui.time - lastInput_, 1.06);
        if (ui.focus && blink < 0.53) {
            float y = area.y + row * lh - s.scroll;
            g.rect({area.x + col * cw, y + 1, 1.6f, lh - 2}, kWhite);
        }
        if (contentH > area.h) {
            float bh = std::max(24.f, c.h * area.h / contentH);
            float by = c.y + (c.h - bh) * (s.scroll / std::max(1.f, maxScroll));
            g.rect({c.r() - 6, by, 3, bh}, rgb(0xFFFFFF, 0.28f), 1.5f);
        }
        g.popClip();

        if (menuOpen_) drawMenu(ui, c);
    }

private:
    struct Session {
        int profile = ProfilePowerShell;
        std::string cwd;
        std::vector<Rich> out;
        std::vector<std::string> history;
        int histPos = 0;
        LineEdit input;
        float scroll = 0;
        bool stick = true;
        std::unique_ptr<Pty> pty;
        std::unique_ptr<Vt> vt;
        int vtScroll = 0;
        int lastSb = 0;
        float scrollAcc = 0;
        bool ctrl = false;
        bool alt = false;
        bool exited = false;
        bool started = false;
        std::string toast;
        double toastT = -10;
        std::string openFile;
        bool closeMe = false;
    };
    struct Layout {
        std::vector<Rect> tabs;
        Rect plus;
        Rect v;
    };

    std::vector<std::unique_ptr<Session>> tabs_;
    int cur_ = 0;
    std::string startDir_;
    bool menuOpen_ = false;
    float menuX_ = 0;
    double lastInput_ = 0;

    Session& curSession() { return *tabs_[(size_t)cur_]; }

    Layout layout(const Rect& bar) const {
        Layout L;
        float x = bar.x + 8;
        float avail = bar.w - 8 - 76;
        float tw = tabs_.empty() ? 200 : clampf(avail / tabs_.size(), 56, 230);
        for (size_t i = 0; i < tabs_.size(); i++) {
            L.tabs.push_back({x, bar.y + 6, tw, bar.h - 6});
            x += tw + 1;
        }
        L.plus = {x + 4, bar.y + 8, 32, bar.h - 14};
        L.v = {x + 38, bar.y + 8, 28, bar.h - 14};
        return L;
    }

    std::string tabTitle(const Session& s) const {
        if (s.profile == ProfilePowerShell) return "PowerShell";
        if (s.profile == ProfileLinux) {
            std::string t;
            if (s.vt) {
                const std::string& raw = s.vt->title();
                size_t i = 0;
                while (i < raw.size()) {
                    uint32_t cp = utf8Decode(raw, i);
                    if (term::inAtlas(cp)) utf8Append(t, cp);
                }
                size_t a = t.find_first_not_of(' ');
                t = a == std::string::npos ? std::string() : t.substr(a);
            }
            return t.empty() ? "Debian" : t;
        }
        return "Command Prompt";
    }

    static void drawProfileIcon(Gfx& g, int profile, const Rect& r) {
        if (profile == ProfileLinux) {
            float u = r.w / 16;
            g.circle(r.cx(), r.cy(), 7.5f * u, rgb(0xD70A53));
            g.arc(r.cx() + 0.6f * u, r.cy(), 3.6f * u, 0.6f, 5.6f, 1.5f * u, kWhite);
            g.circle(r.cx() + 0.6f * u, r.cy(), 1.1f * u, kWhite);
            return;
        }
        if (profile == ProfileCmd) {
            drawIcon(g, IcTerminal, r, kWhite);
            return;
        }
        float u = r.w / 16;
        g.rectV({r.x + 1 * u, r.y + 2 * u, 14 * u, 12 * u}, rgb(0x4D8FE0), rgb(0x1F4E9A), 2 * u);
        g.line(r.x + 4 * u, r.y + 5.5f * u, r.x + 7 * u, r.y + 8 * u, 1.2f * u, kWhite);
        g.line(r.x + 7 * u, r.y + 8 * u, r.x + 4 * u, r.y + 10.5f * u, 1.2f * u, kWhite);
        g.line(r.x + 8.5f * u, r.y + 10.6f * u, r.x + 12 * u, r.y + 10.6f * u, 1.2f * u, kWhite);
    }

    void addTab(int profile, const std::string& cwd, Shell& s) {
        auto t = std::make_unique<Session>();
        t->profile = profile;
        t->cwd = cwd;
        if (profile == ProfileLinux) {
            tabs_.push_back(std::move(t));
            cur_ = (int)tabs_.size() - 1;
            startLinux(*tabs_.back(), "");
            return;
        }
        if (profile == ProfilePowerShell) {
            t->out.push_back({{"WinDroid PowerShell 7.4.6", kFg}});
            t->out.push_back({{"Type 'help' to see the available commands.", kGray}});
            t->out.push_back({});
        } else {
            t->out.push_back({{"WinDroid [Version 11.0.26100]", kFg}});
            t->out.push_back({{"(c) WinDroid. All rights reserved.", kFg}});
            t->out.push_back({});
        }
        tabs_.push_back(std::move(t));
        cur_ = (int)tabs_.size() - 1;
        (void)s;
    }

    void closeTab(int i) {
        if (i < 0 || i >= (int)tabs_.size()) return;
        tabs_.erase(tabs_.begin() + i);
        if (tabs_.empty()) {
            addTab(ProfilePowerShell, startDir_, *shell);
            shell->close(this);
            return;
        }
        if (cur_ >= (int)tabs_.size()) cur_ = (int)tabs_.size() - 1;
    }

    Rich prompt(const Session& s) const {
        if (s.profile == ProfilePowerShell) return {{"PS " + shell->displayPath(s.cwd) + "> ", kFg}};
        return {{shell->displayPath(s.cwd) + ">", kFg}};
    }

    static void wrap(const Rich& line, int cols, std::vector<Rich>& rows) {
        Rich row;
        int n = 0;
        for (auto& sg : line) {
            size_t i = 0;
            std::string part;
            while (i < sg.t.size()) {
                if (n >= cols) {
                    if (!part.empty()) row.push_back({part, sg.c});
                    rows.push_back(row);
                    row.clear();
                    part.clear();
                    n = 0;
                }
                size_t ni = utf8Next(sg.t, i);
                part += sg.t.substr(i, ni - i);
                i = ni;
                n++;
            }
            if (!part.empty()) row.push_back({part, sg.c});
        }
        rows.push_back(row);
    }

    void handleInput(Ui& ui, Session& s) {
        if (!ui.chars.empty() || !ui.keys.empty()) lastInput_ = ui.time;
        for (int k : ui.keys) {
            if (k == KeyUp && !s.history.empty()) {
                s.histPos = std::max(0, s.histPos - 1);
                s.input.set(s.history[(size_t)s.histPos]);
            }
            if (k == KeyDown && !s.history.empty()) {
                s.histPos = std::min((int)s.history.size(), s.histPos + 1);
                s.input.set(s.histPos < (int)s.history.size() ? s.history[(size_t)s.histPos] : "");
            }
            if (k == KeyEscape) s.input.set("");
        }
        bool enter = s.input.apply(ui.chars, ui.keys);
        if (!ui.chars.empty() || !ui.keys.empty()) s.stick = true;
        if (!enter) return;
        std::string cmd = s.input.text;
        Rich echoLine = prompt(s);
        Rich hl = s.profile == ProfilePowerShell ? highlight(cmd) : Rich{{cmd, kFg}};
        echoLine.insert(echoLine.end(), hl.begin(), hl.end());
        s.out.push_back(echoLine);
        if (!cmd.empty()) {
            s.history.push_back(cmd);
            s.histPos = (int)s.history.size();
        }
        s.input.set("");
        bool cleared = false;
        Session* sp = &s;
        run(sp, cmd, cleared);
        if (tabs_.empty()) return;
        bool alive = false;
        for (auto& t : tabs_)
            if (t.get() == sp) alive = true;
        if (!alive) return;
        if (!cleared && sp->profile == ProfileCmd) sp->out.push_back({});
        if (sp->out.size() > 3000) sp->out.erase(sp->out.begin(), sp->out.begin() + (long)(sp->out.size() - 3000));
        sp->stick = true;
    }


    static Color vtColor(uint32_t v, Color def) { return v == Vt::kDefault ? def : rgb(v); }

    void notify(Session& s, const std::string& t) {
        s.toast = t;
        s.toastT = -1;
    }

    void startLinux(Session& s, const std::string& command) {
        if (!s.vt) s.vt = std::make_unique<Vt>(80, 24);
        s.pty.reset();
        s.exited = false;
        s.vtScroll = 0;
        std::string spec = shell->sys("lx.prepare");
        std::vector<std::string> argv, env;
        std::string dir, problem;
        size_t p = 0;
        while (p < spec.size()) {
            size_t nl = spec.find('\n', p);
            if (nl == std::string::npos) nl = spec.size();
            std::string ln = spec.substr(p, nl - p);
            p = nl + 1;
            if (ln.size() < 2 || ln[1] != '\t') continue;
            std::string v = ln.substr(2);
            if (ln[0] == 'A') argv.push_back(v);
            if (ln[0] == 'V') env.push_back(v);
            if (ln[0] == 'D') dir = v;
            if (ln[0] == 'E') problem = v;
            if (ln[0] == 'O') s.openFile = v;
        }
        if (problem.empty() && argv.empty()) problem = "The Linux environment isn't available on this device.";
        if (!problem.empty()) {
            std::string msg = "\x1b[1;31m" + problem + "\x1b[0m\r\n";
            msg += "\x1b[90mType 'wsl --install' in PowerShell to install Debian, then press Enter here to try again.\x1b[0m\r\n";
            s.vt->feed(msg.data(), msg.size());
            s.exited = true;
            return;
        }
        if (!s.started) {
            std::string banner =
                "\x1b[1;38;2;215;10;83mDebian GNU/Linux\x1b[0m on WinDroid \x1b[90m(arm64, proot)\x1b[0m\r\n"
                "\x1b[90mYour C: drive is at\x1b[0m /mnt/c\x1b[90m. Install packages with\x1b[0m pkg install <name>\r\n"
                "Type \x1b[1;33mclaude\x1b[0m to install and start \x1b[38;2;217;119;87mClaude Code\x1b[0m.\r\n\r\n";
            s.vt->feed(banner.data(), banner.size());
            s.started = true;
        }
        auto pty = std::make_unique<Pty>();
        if (!pty->start(argv, env, dir, s.vt->cols(), s.vt->rows())) {
            std::string msg = "\x1b[1;31mCouldn't start Linux: " + pty->error() + "\x1b[0m\r\n";
            s.vt->feed(msg.data(), msg.size());
            s.exited = true;
            return;
        }
        if (!command.empty()) pty->write(command + "\r");
        s.pty = std::move(pty);
        s.lastSb = s.vt->scrollbackSize();
    }

    void pump(Session& s) {
        if (!s.vt) return;
        int sb0 = s.vt->scrollbackSize();
        if (s.pty) {
            std::string out;
            int n = s.pty->read(out, 1 << 20);
            if (!out.empty()) s.vt->feed(out.data(), out.size());
            std::string rep = s.vt->takeReplies();
            if (!rep.empty()) s.pty->write(rep);
            for (auto& u : s.vt->takeOpenRequests()) openUrl(s, u);
            std::string clip;
            if (s.vt->takeClipboard(clip)) {
                shell->sys("clip.set", clip);
                notify(s, "Copied to clipboard");
            }
            if (s.vt->takeBell()) shell->playSound("notify");
            if (!s.openFile.empty() && access(s.openFile.c_str(), F_OK) == 0) {
                std::string list;
                FILE* f = fopen(s.openFile.c_str(), "rb");
                if (f) {
                    char buf[4096];
                    size_t got;
                    while ((got = fread(buf, 1, sizeof buf, f)) > 0 && list.size() < 65536) list.append(buf, got);
                    fclose(f);
                }
                unlink(s.openFile.c_str());
                size_t q = 0;
                while (q < list.size()) {
                    size_t nl = list.find('\n', q);
                    if (nl == std::string::npos) nl = list.size();
                    std::string u = list.substr(q, nl - q);
                    q = nl + 1;
                    while (!u.empty() && (u.back() == '\r' || u.back() == ' ')) u.pop_back();
                    if (!u.empty()) openUrl(s, u);
                }
            }
            if (!s.exited && (n < 0 || (n == 0 && !s.pty->running()))) {
                if (!s.pty->running()) {
                    int code = s.pty->exitCode();
                    if (code == 0) s.closeMe = true;
                    std::string msg = "\r\n\x1b[90m[Process exited with code " + std::to_string(code) + ". Press Enter to restart.]\x1b[0m\r\n";
                    s.vt->feed(msg.data(), msg.size());
                    s.exited = true;
                    s.pty.reset();
                }
            }
        }
        int grew = s.vt->scrollbackSize() - sb0;
        if (s.vtScroll > 0 && grew > 0) s.vtScroll = std::min(s.vt->scrollbackSize(), s.vtScroll + grew);
        s.lastSb = s.vt->scrollbackSize();
    }

    void openUrl(Session& s, const std::string& url) {
        if (url.rfind("http://", 0) != 0 && url.rfind("https://", 0) != 0) return;
        shell->sys("url.open", url);
        notify(s, "Opening in your browser...");
    }

    void send(Session& s, const std::string& data) {
        if (s.exited || !s.pty || data.empty()) return;
        s.pty->write(data);
        s.vtScroll = 0;
    }

    void sendKey(Session& s, int k) {
        if (s.exited) {
            if (k == KeyEnter) startLinux(s, "");
            return;
        }
        bool app = s.vt->appCursor();
        std::string mod = s.ctrl ? "5" : (s.alt ? "3" : "");
        auto arrow = [&](char ch) {
            if (!mod.empty()) return std::string("\x1b[1;") + mod + ch;
            return std::string(app ? "\x1bO" : "\x1b[") + ch;
        };
        std::string seq;
        switch (k) {
            case KeyUp: seq = arrow('A'); break;
            case KeyDown: seq = arrow('B'); break;
            case KeyRight: seq = arrow('C'); break;
            case KeyLeft: seq = arrow('D'); break;
            case KeyHome: seq = arrow('H'); break;
            case KeyEnd: seq = arrow('F'); break;
            case KeyEnter: seq = s.alt ? "\x1b\r" : "\r"; break;
            case KeyBackspace: seq = s.ctrl ? "\x08" : (s.alt ? "\x1b\x7f" : "\x7f"); break;
            case KeyDelete: seq = "\x1b[3~"; break;
            case KeyTab: seq = s.ctrl ? "\t" : (s.alt ? "\x1b\t" : "\t"); break;
            case KeyEscape: seq = "\x1b"; break;
            default: break;
        }
        s.ctrl = s.alt = false;
        send(s, seq);
    }

    void sendChar(Session& s, uint32_t cp) {
        if (s.exited) return;
        std::string out;
        if (s.ctrl && cp < 128) {
            uint32_t u = cp;
            if (u >= 'a' && u <= 'z') u -= 32;
            if (u >= '@' && u <= '_')
                out = std::string(1, (char)(u - '@'));
            else if (u == ' ' || u == '2')
                out = std::string(1, '\0');
            else if (u == '?' || u == '8')
                out = "\x7f";
            else if (u >= '3' && u <= '7')
                out = std::string(1, (char)(u - '3' + 27));
            else
                out = utf8From(cp);
        } else if (cp == 10) {
            out = "\r";
        } else {
            out = utf8From(cp);
        }
        if (s.alt) out = "\x1b" + out;
        s.ctrl = s.alt = false;
        send(s, out);
    }

    void paste(Session& s) {
        std::string t = shell->sys("clip.get");
        if (t.empty()) {
            notify(s, "The clipboard is empty");
            return;
        }
        std::string norm;
        for (size_t i = 0; i < t.size(); i++) {
            if (t[i] == '\r') {
                norm += '\r';
                if (i + 1 < t.size() && t[i + 1] == '\n') i++;
            } else if (t[i] == '\n') {
                norm += '\r';
            } else if (t[i] == '\x1b') {
                continue;
            } else {
                norm += t[i];
            }
        }
        if (s.vt->bracketedPaste()) norm = "\x1b[200~" + norm + "\x1b[201~";
        send(s, norm);
    }

    std::string logicalLine(const Session& s, int index, int col, int& offset) const {
        int first = index;
        while (first > 0 && s.vt->line(first - 1).wrapped) first--;
        std::string text;
        offset = -1;
        int i = first;
        int total = s.vt->scrollbackSize() + s.vt->rows();
        while (i < total) {
            const VtLine& L = s.vt->line(i);
            for (size_t x = 0; x < L.cells.size(); x++) {
                const VtCell& c = L.cells[x];
                if (i == index && (int)x == col) offset = (int)text.size();
                if (c.ch == 0) continue;
                utf8Append(text, c.ch);
            }
            if (!L.wrapped) break;
            i++;
        }
        size_t e = text.find_last_not_of(' ');
        text = e == std::string::npos ? std::string() : text.substr(0, e + 1);
        return text;
    }

    static std::string urlAt(const std::string& text, int offset) {
        size_t p = 0;
        while (true) {
            size_t a = text.find("http", p);
            if (a == std::string::npos) return "";
            if (text.compare(a, 7, "http://") != 0 && text.compare(a, 8, "https://") != 0) {
                p = a + 4;
                continue;
            }
            size_t b = a;
            while (b < text.size()) {
                char ch = text[b];
                if (ch == ' ' || ch == '"' || ch == '\'' || ch == '<' || ch == '>' || ch == '`' || (unsigned char)ch < 32) break;
                b++;
            }
            std::string url = text.substr(a, b - a);
            while (!url.empty() && std::string(".,;:!?").find(url.back()) != std::string::npos) url.pop_back();
            if (!url.empty() && url.back() == ')' && url.find('(') == std::string::npos) url.pop_back();
            if (offset < 0 || (offset >= (int)a && offset <= (int)(a + url.size()))) return url;
            p = b;
        }
    }

    void drawCellGlyph(Gfx& g, uint32_t cp, float x, float y, float cw, float lh, float size, Color c, bool bold, int mono) {
        if (term::drawSpecial(g, cp, x, y, cw, lh, c)) return;
        uint32_t f = term::asciiFallback(cp);
        if (f) cp = f;
        if (cp == ' ') return;
        float ty = y + (lh - g.lineHeight(size, mono)) * 0.5f;
        if (term::inAtlas(cp)) {
            std::string str = utf8From(cp);
            if (bold)
                g.textBold(x, ty, size, str, c, mono);
            else
                g.text(x, ty, size, str, c, mono);
            return;
        }
        int w = Vt::charWidth(cp);
        float bw = cw * w;
        g.stroke({x + bw * 0.18f, y + lh * 0.22f, bw * 0.64f, lh * 0.56f}, alpha(c, 0.6f * c.a), 1.5f, 1);
    }

    void drawLinux(Ui& ui, const Rect& c, Session& s) {
        Gfx& g = *ui.g;
        int mono = shell->monoFont();
        const float size = 13;
        float cw = std::max(1.f, g.textWidth(size, "M", mono));
        float lh = std::floor(g.lineHeight(size, mono) * 1.12f);
        float barH = 42;
        Rect bar{c.x, c.b() - barH, c.w, barH};
        Rect area{c.x + 6, c.y + 4, c.w - 12, c.h - barH - 8};
        int cols = std::max(10, (int)(area.w / cw));
        int rows = std::max(3, (int)(area.h / lh));
        if (!s.vt) s.vt = std::make_unique<Vt>(cols, rows);
        if (cols != s.vt->cols() || rows != s.vt->rows()) {
            s.vt->resize(cols, rows);
            if (s.pty) s.pty->resize(cols, rows);
        }
        if (s.toastT < 0) s.toastT = ui.time;

        if (ui.focus && !menuOpen_) {
            if (!ui.chars.empty() || !ui.keys.empty()) lastInput_ = ui.time;
            for (uint32_t ch : ui.chars) {
                if (ch < 32 && ch != 10) {
                    if (ch == 9)
                        sendKey(s, KeyTab);
                    else if (ch == 13)
                        sendKey(s, KeyEnter);
                    else if (ch == 27)
                        sendKey(s, KeyEscape);
                    else
                        send(s, std::string(1, (char)ch));
                } else {
                    if (s.exited && ch == 10) {
                        sendKey(s, KeyEnter);
                        continue;
                    }
                    sendChar(s, ch);
                }
            }
            for (int k : ui.keys) sendKey(s, k);
        }

        int sb = s.vt->scrollbackSize();
        bool altScr = s.vt->altScreen();
        if (!menuOpen_ && ui.dragging(area)) {
            s.scrollAcc += ui.dy();
            int steps = (int)(s.scrollAcc / lh);
            if (steps != 0) {
                s.scrollAcc -= steps * lh;
                if (altScr) {
                    if (s.vt->mouseMode() && s.vt->mouseSgr()) {
                        int mx = (int)((ui.x - area.x) / cw) + 1, my = (int)((ui.y - area.y) / lh) + 1;
                        for (int i = 0; i < std::abs(steps); i++)
                            send(s, "\x1b[<" + std::to_string(steps > 0 ? 64 : 65) + ";" + std::to_string(mx) + ";" + std::to_string(my) + "M");
                    } else {
                        for (int i = 0; i < std::abs(steps); i++) send(s, std::string(s.vt->appCursor() ? "\x1bO" : "\x1b[") + (steps > 0 ? "A" : "B"));
                    }
                } else {
                    s.vtScroll = std::max(0, std::min(sb, s.vtScroll + steps));
                }
            }
        } else if (!ui.down) {
            s.scrollAcc = 0;
        }
        if (altScr) s.vtScroll = 0;
        int base = sb - s.vtScroll;

        if (!menuOpen_ && ui.clicked(area)) {
            int col = (int)((ui.x - area.x) / cw), row = (int)((ui.y - area.y) / lh);
            const VtLine& L = s.vt->line(base + row);
            std::string link;
            if (col >= 0 && col < (int)L.cells.size() && L.cells[(size_t)col].link) link = s.vt->linkUrl(L.cells[(size_t)col].link);
            if (link.empty()) {
                int off = -1;
                std::string text = logicalLine(s, base + row, col, off);
                if (off >= 0) link = urlAt(text, off);
            }
            if (!link.empty())
                openUrl(s, link);
            else
                ui.requestKeyboard = true;
        }
        if (!menuOpen_ && ui.longPressed(area) && !ui.longFired) {
            int col = (int)((ui.x - area.x) / cw), row = (int)((ui.y - area.y) / lh);
            int off = -1;
            std::string text = logicalLine(s, base + row, col, off);
            std::string url = urlAt(text, off);
            std::string pick = url.empty() ? text : url;
            if (!pick.empty()) {
                shell->sys("clip.set", pick);
                notify(s, url.empty() ? "Line copied" : "Link copied");
                s.toastT = ui.time;
            }
            ui.longFired = true;
        }

        g.pushClip({c.x, c.y, c.w, c.h - barH});
        for (int r = 0; r < rows; r++) {
            const VtLine& L = s.vt->line(base + r);
            float y = area.y + r * lh;
            int n = std::min((int)L.cells.size(), cols);
            int runStart = -1;
            Color runBg{};
            auto flushBg = [&](int end) {
                if (runStart >= 0) g.rect({area.x + runStart * cw, y, (end - runStart) * cw + 0.5f, lh}, runBg);
                runStart = -1;
            };
            for (int x = 0; x < n; x++) {
                const VtCell& cell = L.cells[(size_t)x];
                bool inv = cell.attr & VtInverse;
                uint32_t bgv = inv ? (cell.fg == Vt::kDefault ? 0xCCCCCC : cell.fg) : cell.bg;
                if (inv && cell.fg == Vt::kDefault) bgv = 0xCCCCCC;
                if (!inv && bgv == Vt::kDefault) {
                    flushBg(x);
                    continue;
                }
                Color bc = rgb(bgv);
                if (runStart >= 0 && (bc.r != runBg.r || bc.g != runBg.g || bc.b != runBg.b)) flushBg(x);
                if (runStart < 0) {
                    runStart = x;
                    runBg = bc;
                }
            }
            flushBg(n);

            std::string run;
            float runX = 0;
            Color runC{};
            bool runBold = false;
            auto flush = [&]() {
                if (!run.empty()) {
                    float ty = y + (lh - g.lineHeight(size, mono)) * 0.5f;
                    if (runBold)
                        g.textBold(runX, ty, size, run, runC, mono);
                    else
                        g.text(runX, ty, size, run, runC, mono);
                }
                run.clear();
            };
            for (int x = 0; x < n; x++) {
                const VtCell& cell = L.cells[(size_t)x];
                if (cell.ch == 0) continue;
                bool inv = cell.attr & VtInverse;
                Color fc = inv ? vtColor(cell.bg, kBg) : vtColor(cell.fg, kFg);
                if (cell.attr & VtDim) fc = alpha(fc, 0.6f);
                bool bold = cell.attr & VtBold;
                float px = area.x + x * cw;
                if (cell.attr & (VtUnderline | VtLink)) g.rect({px, y + lh - 2, cw * Vt::charWidth(cell.ch), 1}, (cell.attr & VtUnderline) ? fc : alpha(fc, 0.45f));
                if (cell.attr & VtStrike) g.rect({px, y + lh * 0.5f, cw, 1}, fc);
                if ((cell.attr & VtHidden) || cell.ch == ' ') {
                    flush();
                    continue;
                }
                bool simple = cell.ch > 32 && cell.ch < 0x7F;
                if (simple) {
                    bool same = !run.empty() && fc.r == runC.r && fc.g == runC.g && fc.b == runC.b && fc.a == runC.a && bold == runBold &&
                                std::fabs(runX + utf8Length(run) * cw - px) < 0.5f;
                    if (!same) {
                        flush();
                        runX = px;
                        runC = fc;
                        runBold = bold;
                    }
                    run += (char)cell.ch;
                } else {
                    flush();
                    drawCellGlyph(g, cell.ch, px, y, cw, lh, size, fc, bold, mono);
                }
            }
            flush();
        }

        if (s.vtScroll == 0 && s.vt->cursorVisible() && !s.exited) {
            int cx = s.vt->cursorX(), cy = s.vt->cursorY();
            Rect cr{area.x + cx * cw, area.y + cy * lh, cw, lh};
            if (ui.focus) {
                g.rect(cr, rgb(0xCCCCCC, 0.9f));
                const VtCell& cell = s.vt->line(sb + cy).cells[(size_t)std::min(cx, (int)s.vt->line(sb + cy).cells.size() - 1)];
                if (cell.ch > 32) drawCellGlyph(g, cell.ch, cr.x, cr.y, cw, lh, size, kBg, false, mono);
            } else {
                g.stroke(cr, rgb(0xCCCCCC, 0.8f), 0, 1);
            }
        }

        if (s.vtScroll > 0) {
            float total = (float)(sb + rows);
            float bh = std::max(24.f, area.h * rows / total);
            float by = area.y + (area.h - bh) * (float)(sb - s.vtScroll) / std::max(1.f, (float)sb);
            g.rect({c.r() - 6, by, 3, bh}, rgb(0xFFFFFF, 0.3f), 1.5f);
            Rect jb{c.r() - 46, area.b() - 40, 34, 34};
            g.rect(jb, rgb(0x2C2C2C, 0.95f), 17);
            drawIcon(g, IcGlyphDown, jb.centered(14, 14), kWhite);
            if (ui.clicked(jb)) s.vtScroll = 0;
        }
        if (!s.toast.empty() && ui.time - s.toastT < 2.2) {
            float tw = g.textWidth(12, s.toast) + 28;
            Rect tr{c.cx() - tw / 2, c.y + 12, tw, 30};
            g.rect(tr, rgb(0x2C2C2C, 0.96f), 15);
            g.stroke(tr, rgb(0xFFFFFF, 0.1f), 15, 1);
            g.textIn(tr, 12, s.toast, kWhite, AlignCenter);
        }
        g.popClip();

        drawKeyBar(ui, bar, s);
    }

    void drawKeyBar(Ui& ui, const Rect& bar, Session& s) {
        Gfx& g = *ui.g;
        g.rect(bar, rgb(0x1A1A1A));
        g.rect({bar.x, bar.y, bar.w, 1}, rgb(0xFFFFFF, 0.08f));
        enum { KEsc, KTab, KCtrl, KAlt, KLeft, KDown, KUp, KRight, KCtrlC, KPaste, KKeyboard };
        std::vector<int> keys = {KEsc, KTab, KCtrl, KAlt, KLeft, KDown, KUp, KRight, KCtrlC, KPaste, KKeyboard};
        if (bar.w < 440) keys = {KEsc, KTab, KCtrl, KLeft, KDown, KUp, KRight, KCtrlC, KPaste};
        if (bar.w < 330) keys = {KEsc, KCtrl, KLeft, KUp, KDown, KRight, KPaste};
        float kw = (bar.w - 8) / keys.size();
        for (size_t i = 0; i < keys.size(); i++) {
            int k = keys[i];
            Rect r{bar.x + 4 + i * kw, bar.y + 5, kw - 4, bar.h - 10};
            bool on = (k == KCtrl && s.ctrl) || (k == KAlt && s.alt);
            if (on) g.rect(r, rgb(0x3B78FF, 0.55f), 5);
            if (ui.held(r)) g.rect(r, rgb(0xFFFFFF, 0.14f), 5);
            Rect ic = r.centered(14, 14);
            switch (k) {
                case KEsc: g.textIn(r, 12, "Esc", kWhite, AlignCenter); break;
                case KTab: g.textIn(r, 12, "Tab", kWhite, AlignCenter); break;
                case KCtrl: g.textIn(r, 12, "Ctrl", kWhite, AlignCenter); break;
                case KAlt: g.textIn(r, 12, "Alt", kWhite, AlignCenter); break;
                case KLeft: drawIcon(g, IcGlyphBack, ic, kWhite); break;
                case KRight: drawIcon(g, IcGlyphForward, ic, kWhite); break;
                case KUp: drawIcon(g, IcGlyphUp, ic, kWhite); break;
                case KDown: drawIcon(g, IcGlyphDown, ic, kWhite); break;
                case KCtrlC: g.textIn(r, 12, "^C", kWhite, AlignCenter); break;
                case KPaste: g.textIn(r, 12, "Paste", kWhite, AlignCenter); break;
                case KKeyboard: drawIcon(g, IcGlyphKeyboard, r.centered(18, 18), kWhite); break;
                default: break;
            }
            if (!ui.clicked(r)) continue;
            lastInput_ = ui.time;
            switch (k) {
                case KEsc: sendKey(s, KeyEscape); break;
                case KTab: sendKey(s, KeyTab); break;
                case KCtrl: s.ctrl = !s.ctrl; break;
                case KAlt: s.alt = !s.alt; break;
                case KLeft: sendKey(s, KeyLeft); break;
                case KRight: sendKey(s, KeyRight); break;
                case KUp: sendKey(s, KeyUp); break;
                case KDown: sendKey(s, KeyDown); break;
                case KCtrlC:
                    s.ctrl = s.alt = false;
                    if (s.exited)
                        sendKey(s, KeyEnter);
                    else
                        send(s, "\x03");
                    break;
                case KPaste: paste(s); break;
                case KKeyboard: ui.requestKeyboard = true; break;
                default: break;
            }
        }
    }

    void drawMenu(Ui& ui, const Rect& c) {
        Gfx& g = *ui.g;
        const char* items[] = {"PowerShell", "Command Prompt", "Debian (Linux)", "Clear buffer", "Close other tabs"};
        int n = 5;
        Rect m{std::min(menuX_, c.r() - 230), c.y + 4, 222, n * 36.f + 8 + 9};
        g.shadow(m, 8, 16, rgb(0x000000, 0.6f));
        g.rect(m, rgb(0x2C2C2C), 8);
        g.stroke(m, rgb(0xFFFFFF, 0.08f), 8, 1);
        int chosen = -1;
        float y = m.y + 4;
        for (int i = 0; i < n; i++) {
            if (i == 3) {
                g.rect({m.x + 8, y + 4, m.w - 16, 1}, rgb(0xFFFFFF, 0.1f));
                y += 9;
            }
            Rect r{m.x + 4, y, m.w - 8, 34};
            if (ui.held(r)) g.rect(r, rgb(0xFFFFFF, 0.08f), 4);
            if (i < 3)
                drawProfileIcon(g, i, {r.x + 10, r.cy() - 8, 16, 16});
            else
                drawIcon(g, i == 3 ? IcGlyphTrash : IcGlyphClose, {r.x + 10, r.cy() - 8, 16, 16}, kWhite);
            g.textIn({r.x + 38, r.y, r.w - 40, r.h}, 12.5f, items[i], kWhite);
            if (ui.clicked(r)) chosen = i;
            y += 36;
        }
        if (chosen >= 0) {
            menuOpen_ = false;
            if (chosen == 0) addTab(ProfilePowerShell, curSession().cwd, *shell);
            if (chosen == 1) addTab(ProfileCmd, curSession().cwd, *shell);
            if (chosen == 2) addTab(ProfileLinux, curSession().cwd, *shell);
            if (chosen == 3) {
                Session& cs = curSession();
                cs.out.clear();
                if (cs.vt && cs.pty && !cs.exited) cs.pty->write(std::string(1, '\x0c'));
            }
            if (chosen == 4) {
                auto keep = std::move(tabs_[(size_t)cur_]);
                tabs_.clear();
                tabs_.push_back(std::move(keep));
                cur_ = 0;
            }
        } else if (ui.released && !ui.dragged && !m.contains(ui.x, ui.y)) {
            menuOpen_ = false;
        }
    }

    void say(Session& s, const std::string& t, Color c = kFg) { s.out.push_back({{t, c}}); }

    void err(Session& s, const std::string& t) { say(s, t, s.profile == ProfilePowerShell ? kRed : kFg); }

    std::string arg1(const std::vector<std::string>& a, size_t from = 1) {
        for (size_t i = from; i < a.size(); i++)
            if (a[i].empty() || a[i][0] != '-') return a[i];
        return "";
    }

    bool hasFlag(const std::vector<std::string>& a, const std::string& f) {
        for (auto& x : a)
            if (toLower(x) == f) return true;
        return false;
    }

    std::string flagValue(const std::vector<std::string>& a, const std::string& f) {
        for (size_t i = 0; i + 1 < a.size(); i++)
            if (toLower(a[i]) == f) return a[i + 1];
        return "";
    }

    void listDir(Session& s, const std::string& target, const std::string& shown) {
        Shell* sh = shell;
        std::string p = target.empty() ? s.cwd : sh->realPath(target, s.cwd);
        bool ps = s.profile == ProfilePowerShell;
        if (!fs::isDir(p)) {
            if (ps)
                err(s, "Get-ChildItem: Cannot find path '" + sh->displayPath(p) + "' because it does not exist.");
            else
                say(s, "File Not Found");
            return;
        }
        auto entries = fs::list(p);
        if (ps) {
            say(s, "");
            say(s, "    Directory: " + sh->displayPath(p), kFg);
            say(s, "");
            say(s, "Mode                 LastWriteTime         Length Name", kGreen);
            say(s, "----                 -------------         ------ ----", kGreen);
            for (auto& e : entries) {
                struct tm lt;
                localtime_r(&e.mtime, &lt);
                char buf[32];
                strftime(buf, sizeof buf, "%d/%m/%Y    %H:%M", &lt);
                std::string left = std::string(e.dir ? "d----" : "-a---") + "          " + buf;
                std::string len = e.dir ? std::string(15, ' ') : padLeft(std::to_string(e.size), 15);
                s.out.push_back({{left + len + " ", kFg}, {e.name, e.dir ? kBlue : kFg}});
            }
            say(s, "");
            return;
        }
        (void)shown;
        say(s, " Volume in drive C has no label.");
        say(s, "");
        say(s, " Directory of " + sh->displayPath(p));
        say(s, "");
        int files = 0, dirs = 0;
        long long bytes = 0;
        for (auto& e : entries) {
            std::string ts = fs::formatTime(e.mtime);
            if (e.dir) {
                say(s, ts + "    <DIR>          " + e.name);
                dirs++;
            } else {
                say(s, ts + "    " + padLeft(std::to_string(e.size), 14) + " " + e.name);
                files++;
                bytes += e.size;
            }
        }
        say(s, padLeft(std::to_string(files), 16) + " File(s) " + padLeft(std::to_string(bytes), 14) + " bytes");
        long long total = 0, freeB = 0;
        fs::diskUsage(p, total, freeB);
        say(s, padLeft(std::to_string(dirs), 16) + " Dir(s)  " + padLeft(std::to_string(freeB), 14) + " bytes free");
    }

    void tree(Session& s, const std::string& dir, const std::string& prefix, int depth) {
        if (depth > 6) return;
        std::vector<fs::Entry> ds;
        for (auto& e : fs::list(dir))
            if (e.dir) ds.push_back(e);
        for (size_t i = 0; i < ds.size(); i++) {
            bool last = i + 1 == ds.size();
            say(s, prefix + (last ? "\\---" : "+---") + ds[i].name);
            tree(s, fs::join(dir, ds[i].name), prefix + (last ? "    " : "|   "), depth + 1);
        }
    }

    void help(Session& s) {
        bool ps = s.profile == ProfilePowerShell;
        if (ps) {
            say(s, "");
            say(s, "Commands and aliases", kGreen);
            say(s, "--------------------", kGreen);
        }
        const char* rows[][2] = {
            {"cd / Set-Location", "Change the current directory"},
            {"ls / dir / Get-ChildItem", "List files and folders"},
            {"cat / type / Get-Content", "Show a text file"},
            {"mkdir / New-Item", "Create a folder (New-Item -ItemType File for files)"},
            {"rm / del / Remove-Item", "Delete a file or folder"},
            {"mv / move / Move-Item", "Move a file or folder"},
            {"cp / copy / Copy-Item", "Copy a file"},
            {"ren / Rename-Item", "Rename a file or folder"},
            {"pwd / Get-Location", "Show the current directory"},
            {"echo / Write-Output", "Print text"},
            {"cls / clear / Clear-Host", "Clear the screen"},
            {"Get-Date / date / time", "Show the date and time"},
            {"tree", "Show the folder structure"},
            {"systeminfo / ipconfig / ping", "System and network information"},
            {"history", "Show the command history"},
            {"start <app> / Start-Process", "Open notepad, calc, paint, explorer, browser, settings"},
            {"powershell / cmd", "Open a new tab with that shell"},
            {"wsl / bash / debian", "Open a Debian Linux tab (wsl --install installs it)"},
            {"claude", "Install and start Claude Code in the Linux tab"},
            {"pkg install <name>", "Install Linux packages, like Termux (pkg help)"},
            {"shutdown /s /r /l", "Shut down, restart or lock WinDroid"},
            {"exit", "Close the tab"},
        };
        for (auto& r : rows) {
            if (ps)
                s.out.push_back({{padRight(r[0], 32), kYellow}, {r[1], kFg}});
            else
                say(s, padRight(r[0], 32) + r[1]);
        }
        if (ps) say(s, "");
    }

    bool openApp(const std::string& name, Session& s) {
        std::string w = toLower(name);
        Shell* sh = shell;
        if (w == "explorer" || w == "explorer.exe" || w == ".") sh->open(AppKind::Explorer, s.cwd);
        else if (w == "notepad" || w == "notepad.exe") sh->open(AppKind::Notepad);
        else if (w == "calc" || w == "calc.exe") sh->open(AppKind::Calculator);
        else if (w == "paint" || w == "mspaint" || w == "mspaint.exe") sh->open(AppKind::Paint);
        else if (w == "settings" || w == "ms-settings:") sh->open(AppKind::Settings);
        else if (w == "ms-settings:storage" || w == "ms-settings:storagesense" || w == "ms-settings:tempfiles")
            sh->open(AppKind::Settings, "storage");
        else if (w == "mines" || w == "minesweeper") sh->open(AppKind::Minesweeper);
        else if (w == "browser" || w == "chrome" || w == "msedge") sh->open(AppKind::Browser);
        else if (w.rfind("http://", 0) == 0 || w.rfind("https://", 0) == 0) sh->open(AppKind::Browser, name);
        else if (w == "cmd" || w == "cmd.exe") addTab(ProfileCmd, s.cwd, *sh);
        else if (w == "powershell" || w == "pwsh" || w == "powershell.exe") addTab(ProfilePowerShell, s.cwd, *sh);
        else {
            std::string p = sh->realPath(name, s.cwd);
            if (!fs::exists(p)) return false;
            sh->openFile(p);
        }
        return true;
    }

    void run(Session*& sp, const std::string& line, bool& cleared) {
        Session& s = *sp;
        auto a = splitArgs(line);
        if (a.empty()) return;
        std::string c = toLower(a[0]);
        bool ps = s.profile == ProfilePowerShell;
        Shell* sh = shell;
        std::string target = arg1(a);
        std::string restText;
        {
            size_t sp0 = line.find(' ');
            if (sp0 != std::string::npos) {
                size_t st = line.find_first_not_of(' ', sp0);
                if (st != std::string::npos) restText = line.substr(st);
            }
        }

        if (c == "help" || c == "get-help" || c == "man" || c == "/?") {
            help(s);
        } else if (c == "cls" || c == "clear" || c == "clear-host") {
            s.out.clear();
            cleared = true;
        } else if (c == "echo" || c == "write-output" || c == "write-host") {
            std::string t;
            for (size_t i = 1; i < a.size(); i++) t += (i > 1 ? " " : "") + a[i];
            if (!ps && a.size() < 2) t = "ECHO is on.";
            say(s, t);
        } else if (c == "ver") {
            say(s, "");
            say(s, "WinDroid [Version 11.0.26100]");
        } else if (c == "$psversiontable") {
            say(s, "");
            say(s, "Name                           Value", kGreen);
            say(s, "----                           -----", kGreen);
            say(s, "PSVersion                      7.4.6");
            say(s, "PSEdition                      Core");
            say(s, "OS                             WinDroid 11 on Android " + sh->platform().osVersion);
            say(s, "Platform                       Win32NT");
            say(s, "");
        } else if (c == "whoami") {
            say(s, "windroid\\" + toLower(sh->config().user));
        } else if (c == "hostname") {
            say(s, sh->platform().model);
        } else if (c == "get-date" || c == "date" || c == "time") {
            time_t t = time(nullptr);
            struct tm lt;
            localtime_r(&t, &lt);
            char buf[80];
            const char* f = ps ? "%A, %d %B %Y %H:%M:%S" : (c == "date" ? "The current date is: %a %d/%m/%Y" : "The current time is: %H:%M:%S");
            strftime(buf, sizeof buf, f, &lt);
            if (ps) say(s, "");
            say(s, buf);
            if (ps) say(s, "");
        } else if (c == "pwd" || c == "gl" || c == "get-location") {
            say(s, "");
            say(s, "Path", kGreen);
            say(s, "----", kGreen);
            say(s, sh->displayPath(s.cwd));
            say(s, "");
        } else if (c == "cd" || c == "chdir" || c == "sl" || c == "set-location" || c == "cd.." || c == "cd\\") {
            if (c == "cd..") target = "..";
            if (c == "cd\\") target = "\\";
            if (target.empty()) {
                if (ps)
                    s.cwd = sh->userDir();
                else
                    say(s, sh->displayPath(s.cwd));
                return;
            }
            if (target == "~") {
                s.cwd = sh->userDir();
                return;
            }
            std::string p = sh->realPath(target, s.cwd);
            if (fs::isDir(p))
                s.cwd = p;
            else if (ps)
                err(s, "Set-Location: Cannot find path '" + sh->displayPath(p) + "' because it does not exist.");
            else
                say(s, "The system cannot find the path specified.");
        } else if (c == "ls" || c == "dir" || c == "gci" || c == "get-childitem") {
            listDir(s, target, a[0]);
        } else if (c == "cat" || c == "type" || c == "gc" || c == "get-content") {
            std::string p = sh->realPath(target, s.cwd);
            std::string data;
            if (target.empty() || fs::isDir(p) || !fs::readText(p, data)) {
                if (ps)
                    err(s, "Get-Content: Cannot find path '" + sh->displayPath(p) + "' because it does not exist.");
                else
                    say(s, "The system cannot find the file specified.");
                return;
            }
            std::stringstream ss(data);
            std::string l;
            while (std::getline(ss, l)) say(s, l);
        } else if (c == "mkdir" || c == "md" || c == "new-item" || c == "ni") {
            std::string name = target;
            if (c == "new-item" || c == "ni") {
                std::string nm = flagValue(a, "-name");
                if (!nm.empty()) name = nm;
            }
            if (name.empty()) {
                err(s, ps ? "New-Item: Missing an argument for parameter 'Path'." : "The syntax of the command is incorrect.");
                return;
            }
            std::string p = sh->realPath(name, s.cwd);
            std::string type = toLower(flagValue(a, "-itemtype"));
            if (type.empty()) type = toLower(flagValue(a, "-type"));
            bool file = (c == "new-item" || c == "ni") && type == "file";
            if (fs::exists(p)) {
                err(s, ps ? "New-Item: An item with the specified name " + sh->displayPath(p) + " already exists."
                          : "A subdirectory or file " + name + " already exists.");
                return;
            }
            if (file)
                fs::writeText(p, "");
            else
                fs::makeDirs(p);
            sh->notifyFs();
            if (ps) {
                say(s, "");
                say(s, "    Directory: " + sh->displayPath(fs::parent(p)));
                say(s, "");
                say(s, "Mode                 LastWriteTime         Length Name", kGreen);
                say(s, "----                 -------------         ------ ----", kGreen);
                time_t t = time(nullptr);
                struct tm lt;
                localtime_r(&t, &lt);
                char buf[32];
                strftime(buf, sizeof buf, "%d/%m/%Y    %H:%M", &lt);
                std::string left = std::string(file ? "-a---" : "d----") + "          " + buf;
                std::string len = file ? padLeft("0", 15) : std::string(15, ' ');
                s.out.push_back({{left + len + " ", kFg}, {fs::baseName(p), file ? kFg : kBlue}});
                say(s, "");
            }
        } else if (c == "rm" || c == "del" || c == "erase" || c == "rmdir" || c == "rd" || c == "remove-item" || c == "ri") {
            std::string p = sh->realPath(target, s.cwd);
            if (target.empty() || !fs::exists(p)) {
                err(s, ps ? "Remove-Item: Cannot find path '" + sh->displayPath(p) + "' because it does not exist."
                          : "Could Not Find " + sh->displayPath(p));
                return;
            }
            if (p == sh->root() || s.cwd.compare(0, p.size(), p) == 0) {
                err(s, ps ? "Remove-Item: The process cannot access the file because it is being used by another process."
                          : "The process cannot access the file because it is being used by another process.");
                return;
            }
            if (!ps && (c == "del" || c == "erase") && fs::isDir(p)) {
                say(s, "Could Not Find " + sh->displayPath(p));
                return;
            }
            fs::removeAll(p);
            sh->notifyFs();
        } else if (c == "ren" || c == "rename" || c == "rename-item" || c == "rni" || c == "mv" || c == "move" ||
                   c == "move-item" || c == "mi") {
            std::vector<std::string> plain;
            for (size_t i = 1; i < a.size(); i++)
                if (!a[i].empty() && a[i][0] != '-') plain.push_back(a[i]);
            if (plain.size() < 2) {
                err(s, ps ? "Missing an argument for parameter 'Destination'." : "The syntax of the command is incorrect.");
                return;
            }
            bool rename = c == "ren" || c == "rename" || c == "rename-item" || c == "rni";
            std::string from = sh->realPath(plain[0], s.cwd);
            std::string to = rename ? fs::join(fs::parent(from), plain[1]) : sh->realPath(plain[1], s.cwd);
            if (!rename && fs::isDir(to)) to = fs::join(to, fs::baseName(from));
            if (!fs::exists(from) || !fs::renamePath(from, to)) {
                err(s, ps ? "Cannot find path '" + sh->displayPath(from) + "' because it does not exist."
                          : "The system cannot find the file specified.");
                return;
            }
            sh->notifyFs();
        } else if (c == "cp" || c == "copy" || c == "copy-item" || c == "cpi") {
            std::vector<std::string> plain;
            for (size_t i = 1; i < a.size(); i++)
                if (!a[i].empty() && a[i][0] != '-') plain.push_back(a[i]);
            if (plain.size() < 2) {
                err(s, ps ? "Copy-Item: Missing an argument for parameter 'Destination'." : "The syntax of the command is incorrect.");
                return;
            }
            std::string from = sh->realPath(plain[0], s.cwd);
            std::string to = sh->realPath(plain[1], s.cwd);
            if (fs::isDir(to)) to = fs::join(to, fs::baseName(from));
            std::vector<unsigned char> data;
            if (!fs::readBinary(from, data) || !fs::writeBinary(to, data)) {
                err(s, ps ? "Copy-Item: Cannot find path '" + sh->displayPath(from) + "' because it does not exist."
                          : "The system cannot find the file specified.");
                return;
            }
            if (!ps) say(s, "        1 file(s) copied.");
            sh->notifyFs();
        } else if (c == "tree") {
            say(s, "Folder PATH listing");
            say(s, sh->displayPath(s.cwd));
            tree(s, s.cwd, "", 0);
        } else if (c == "history" || c == "h" || c == "get-history") {
            for (size_t i = 0; i < s.history.size(); i++) say(s, padLeft(std::to_string(i + 1), 4) + " " + s.history[i]);
        } else if (c == "systeminfo") {
            const Platform& p = sh->platform();
            say(s, "");
            say(s, "Host Name:                 " + p.model);
            say(s, "OS Name:                   WinDroid 11 Home");
            say(s, "OS Version:                11.0.26100 Build 26100");
            say(s, "System Manufacturer:       " + p.manufacturer);
            say(s, "System Model:              " + p.model);
            say(s, "System Type:               ARM64-based PC (" + p.abi + ")");
            say(s, "Processor(s):              " + std::to_string(sysconf(_SC_NPROCESSORS_ONLN)) + " Processor(s) Installed.");
            say(s, "Android Version:           " + (p.osVersion.empty() ? std::string("Unknown") : p.osVersion));
        } else if (c == "ipconfig") {
            say(s, "");
            say(s, "WinDroid IP Configuration");
            say(s, "");
            say(s, "Wireless LAN adapter Wi-Fi:");
            say(s, "");
            say(s, "   Connection-specific DNS Suffix  . : home");
            say(s, "   IPv4 Address. . . . . . . . . . . : 192.168.0.42");
            say(s, "   Subnet Mask . . . . . . . . . . . : 255.255.255.0");
            say(s, "   Default Gateway . . . . . . . . . : 192.168.0.1");
        } else if (c == "ping" || c == "test-connection") {
            std::string host = target.empty() ? "localhost" : target;
            say(s, "");
            say(s, "Pinging " + host + " with 32 bytes of data:");
            for (int i = 0; i < 4; i++) say(s, "Reply from " + host + ": bytes=32 time=" + std::to_string(12 + (i * 7) % 9) + "ms TTL=117");
        } else if (c == "start" || c == "start-process" || c == "saps" || c == "ii" || c == "invoke-item") {
            std::string w = target.empty() ? "explorer" : target;
            if (!openApp(w, s)) err(s, ps ? "Start-Process: This command cannot be run because \"" + w + "\" was not found."
                                         : "WinDroid cannot find '" + w + "'. Make sure you typed the name correctly, and then try again.");
        } else if (c == "notepad" || c == "notepad.exe") {
            sh->open(AppKind::Notepad, target.empty() ? "" : sh->realPath(target, s.cwd));
        } else if (c == "explorer" || c == "explorer.exe") {
            sh->open(AppKind::Explorer, target.empty() ? s.cwd : sh->realPath(target, s.cwd));
        } else if (c == "calc" || c == "calc.exe" || c == "mspaint" || c == "paint" || c == "browser" || c == "chrome" ||
                   c == "msedge" || c == "winver") {
            if (c == "winver")
                sh->open(AppKind::Settings, "about");
            else if (c == "browser" || c == "chrome" || c == "msedge")
                sh->open(AppKind::Browser, restText);
            else
                openApp(c, s);
        } else if (c == "cmd" || c == "cmd.exe") {
            addTab(ProfileCmd, s.cwd, *sh);
        } else if (c == "powershell" || c == "pwsh" || c == "powershell.exe" || c == "pwsh.exe") {
            addTab(ProfilePowerShell, s.cwd, *sh);
        } else if (c == "wsl" || c == "wsl.exe" || c == "bash" || c == "bash.exe" || c == "debian" || c == "linux" ||
                   c == "claude" || c == "claude.exe" || c == "pkg" || c == "apt" || c == "apt-get") {
            std::string sub = toLower(arg1(a));
            if ((c == "wsl" || c == "wsl.exe") && (sub == "--install" || sub == "-i" || hasFlag(a, "--install"))) {
                std::string st = sh->sys("rt.status");
                if (st.size() > 2 && st[2] == '1') {
                    say(s, "Debian is already installed. Type 'wsl' to open it.");
                } else {
                    sh->sys("rt.install", "");
                    say(s, "Installing Debian (the Linux environment of the Windows compatibility runtime)...");
                    say(s, "This downloads a few hundred MB. Follow the progress in Settings > Apps.", kGray);
                }
            } else if ((c == "wsl" || c == "wsl.exe") && (hasFlag(a, "--status") || hasFlag(a, "-l") || hasFlag(a, "--list"))) {
                std::string st = sh->sys("rt.status");
                bool on = st.size() > 2 && st[2] == '1';
                say(s, on ? "  NAME      STATE" : "There are no installed distributions. Run 'wsl --install' to install Debian.");
                if (on) say(s, "* Debian    Ready");
            } else {
                std::string run;
                if (c == "claude" || c == "claude.exe" || c == "pkg" || c == "apt" || c == "apt-get") {
                    run = c == "claude.exe" ? "claude" : c;
                    if (!restText.empty()) run += " " + restText;
                } else if (!restText.empty() && restText != "~") {
                    run = restText;
                    if (run.rfind("-e ", 0) == 0 || run.rfind("--exec ", 0) == 0) run = run.substr(run.find(' ') + 1);
                }
                auto t = std::make_unique<Session>();
                t->profile = ProfileLinux;
                t->cwd = s.cwd;
                tabs_.push_back(std::move(t));
                cur_ = (int)tabs_.size() - 1;
                startLinux(*tabs_.back(), run);
            }
        } else if (c == "shutdown" || c == "stop-computer" || c == "restart-computer") {
            std::string f = toLower(restText);
            if (c == "stop-computer" || f.find("/s") != std::string::npos)
                sh->shutdown();
            else if (c == "restart-computer" || f.find("/r") != std::string::npos)
                sh->restart();
            else if (f.find("/l") != std::string::npos)
                sh->lock();
            else
                say(s, "Usage: shutdown [/s | /r | /l]");
        } else if (c == "exit") {
            for (size_t i = 0; i < tabs_.size(); i++)
                if (tabs_[i].get() == sp) {
                    sp = nullptr;
                    closeTab((int)i);
                    break;
                }
        } else if (ps) {
            err(s, a[0] + ": The term '" + a[0] + "' is not recognized as a name of a cmdlet, function, script file, or executable program.");
            err(s, "Check the spelling of the name, or if a path was included, verify that the path is correct and try again.");
        } else {
            say(s, "'" + a[0] + "' is not recognized as an internal or external command,");
            say(s, "operable program or batch file.");
        }
    }
};

std::unique_ptr<AppWindow> makeTerminal(Shell& s, const std::string& arg) { return std::make_unique<TerminalWindow>(s, arg); }

}
