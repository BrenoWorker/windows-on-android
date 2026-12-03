#include "Vt.h"

#include <cstdio>
#include <cstdlib>

namespace wd {

namespace {

struct Range {
    uint32_t a, b;
};

const Range kZero[] = {
    {0x0300, 0x036F}, {0x0483, 0x0489}, {0x0591, 0x05BD}, {0x0610, 0x061A}, {0x064B, 0x065F}, {0x0E31, 0x0E31},
    {0x0E34, 0x0E3A}, {0x1AB0, 0x1AFF}, {0x1DC0, 0x1DFF}, {0x200B, 0x200F}, {0x2028, 0x202E}, {0x2060, 0x2064},
    {0x20D0, 0x20FF}, {0xFE00, 0xFE0F}, {0xFE20, 0xFE2F}, {0xFEFF, 0xFEFF}, {0x1F3FB, 0x1F3FF}, {0xE0000, 0xE01EF},
};

const Range kWide[] = {
    {0x1100, 0x115F}, {0x231A, 0x231B}, {0x2329, 0x232A}, {0x23E9, 0x23EC}, {0x23F0, 0x23F0}, {0x23F3, 0x23F3},
    {0x25FD, 0x25FE}, {0x2614, 0x2615}, {0x2648, 0x2653}, {0x267F, 0x267F}, {0x2693, 0x2693}, {0x26A1, 0x26A1},
    {0x26AA, 0x26AB}, {0x26BD, 0x26BE}, {0x26C4, 0x26C5}, {0x26CE, 0x26CE}, {0x26D4, 0x26D4}, {0x26EA, 0x26EA},
    {0x26F2, 0x26F3}, {0x26F5, 0x26F5}, {0x26FA, 0x26FA}, {0x26FD, 0x26FD}, {0x2705, 0x2705}, {0x270A, 0x270B},
    {0x2728, 0x2728}, {0x274C, 0x274C}, {0x274E, 0x274E}, {0x2753, 0x2755}, {0x2757, 0x2757}, {0x2795, 0x2797},
    {0x27B0, 0x27B0}, {0x27BF, 0x27BF}, {0x2B1B, 0x2B1C}, {0x2B50, 0x2B50}, {0x2B55, 0x2B55}, {0x2E80, 0x303E},
    {0x3041, 0x33FF}, {0x3400, 0x4DBF}, {0x4E00, 0x9FFF}, {0xA000, 0xA4CF}, {0xAC00, 0xD7A3}, {0xF900, 0xFAFF},
    {0xFE30, 0xFE4F}, {0xFF00, 0xFF60}, {0xFFE0, 0xFFE6}, {0x1F004, 0x1F004}, {0x1F0CF, 0x1F0CF}, {0x1F18E, 0x1F18E},
    {0x1F191, 0x1F19A}, {0x1F200, 0x1F251}, {0x1F300, 0x1F64F}, {0x1F680, 0x1F6FF}, {0x1F7E0, 0x1F7EB},
    {0x1F90C, 0x1F9FF}, {0x1FA70, 0x1FAFF}, {0x20000, 0x3FFFD},
};

bool inRanges(uint32_t cp, const Range* r, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (cp >= r[i].a && cp <= r[i].b) return true;
    return false;
}

const uint32_t kPalette16[] = {0x0C0C0C, 0xC50F1F, 0x13A10E, 0xC19C00, 0x0037DA, 0x881798, 0x3A96DD, 0xCCCCCC,
                               0x767676, 0xE74856, 0x16C60C, 0xF9F1A5, 0x3B78FF, 0xB4009E, 0x61D6D6, 0xF2F2F2};

std::string base64Decode(const std::string& in) {
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+' || c == '-') return 62;
        if (c == '/' || c == '_') return 63;
        return -1;
    };
    std::string out;
    int buf = 0, bits = 0;
    for (char c : in) {
        int v = val(c);
        if (v < 0) continue;
        buf = (buf << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out += (char)((buf >> bits) & 0xFF);
        }
    }
    return out;
}

}

int Vt::charWidth(uint32_t cp) {
    if (cp < 0x300) return 1;
    if (inRanges(cp, kZero, sizeof kZero / sizeof kZero[0])) return 0;
    if (inRanges(cp, kWide, sizeof kWide / sizeof kWide[0])) return 2;
    return 1;
}

uint32_t Vt::paletteColor(int i) {
    if (i < 0) return kDefault;
    if (i < 16) return kPalette16[i];
    if (i < 232) {
        int v = i - 16;
        int r = v / 36, g = (v / 6) % 6, b = v % 6;
        auto c = [](int x) { return x == 0 ? 0 : 55 + x * 40; };
        return (uint32_t)(c(r) << 16 | c(g) << 8 | c(b));
    }
    if (i < 256) {
        int l = 8 + (i - 232) * 10;
        return (uint32_t)(l << 16 | l << 8 | l);
    }
    return kDefault;
}

Vt::Vt(int cols, int rows) : cols_(std::max(2, cols)), rows_(std::max(2, rows)) { reset(); }

VtCell Vt::blankCell() const {
    VtCell c;
    c.bg = bg_;
    return c;
}

VtLine Vt::blankLine() const {
    VtLine l;
    l.cells.assign((size_t)cols_, blankCell());
    return l;
}

void Vt::reset() {
    fg_ = bg_ = kDefault;
    attr_ = 0;
    link_ = 0;
    main_.assign((size_t)rows_, blankLine());
    altBuf_.assign((size_t)rows_, blankLine());
    alt_ = false;
    cx_ = cy_ = 0;
    wrapNext_ = false;
    top_ = 0;
    bottom_ = rows_ - 1;
    autowrap_ = true;
    origin_ = insert_ = lnm_ = false;
    cursorOn_ = true;
    appCursor_ = paste_ = false;
    mouse_ = 0;
    mouseSgr_ = false;
    saved_ = savedAlt_ = Saved();
    tabs_.assign((size_t)cols_, false);
    for (int i = 8; i < cols_; i += 8) tabs_[(size_t)i] = true;
    state_ = Ground;
    version_++;
}

const VtLine& Vt::line(int index) const {
    static VtLine empty;
    int sb = (int)scrollback_.size();
    if (index < 0) return empty;
    if (index < sb) return scrollback_[(size_t)index];
    const std::vector<VtLine>& s = alt_ ? altBuf_ : main_;
    index -= sb;
    if (index < (int)s.size()) return s[(size_t)index];
    return empty;
}

const std::string& Vt::linkUrl(uint16_t id) const {
    static std::string none;
    if (id == 0 || id > links_.size()) return none;
    return links_[id - 1];
}

std::string Vt::takeReplies() {
    std::string r;
    r.swap(replies_);
    return r;
}

std::vector<std::string> Vt::takeOpenRequests() {
    std::vector<std::string> r;
    r.swap(opens_);
    return r;
}

bool Vt::takeClipboard(std::string& text) {
    if (!clipReady_) return false;
    clipReady_ = false;
    text.swap(clip_);
    clip_.clear();
    return true;
}

bool Vt::takeBell() {
    bool b = bell_;
    bell_ = false;
    return b;
}

void Vt::resize(int cols, int rows) {
    cols = std::max(2, cols);
    rows = std::max(2, rows);
    if (cols == cols_ && rows == rows_) return;
    auto blank = [](const VtLine& l) {
        for (auto& c : l.cells)
            if ((c.ch != ' ' && c.ch != 0) || c.bg != kDefault) return false;
        return true;
    };
    for (auto& l : main_) l.cells.resize((size_t)cols, VtCell());
    for (auto& l : altBuf_) l.cells.resize((size_t)cols, VtCell());
    for (auto& l : scrollback_)
        if ((int)l.cells.size() < cols) l.cells.resize((size_t)cols, VtCell());
    int& mainY = alt_ ? saved_.y : cy_;
    while ((int)main_.size() > rows) {
        if ((int)main_.size() - 1 > mainY && blank(main_.back())) {
            main_.pop_back();
            continue;
        }
        scrollback_.push_back(main_.front());
        if (scrollback_.size() > maxScrollback_) scrollback_.pop_front();
        main_.erase(main_.begin());
        mainY--;
    }
    while ((int)main_.size() < rows) {
        if (!scrollback_.empty()) {
            VtLine l = scrollback_.back();
            scrollback_.pop_back();
            l.cells.resize((size_t)cols, VtCell());
            main_.insert(main_.begin(), l);
            mainY++;
        } else {
            VtLine l;
            l.cells.assign((size_t)cols, VtCell());
            main_.push_back(l);
        }
    }
    mainY = std::max(0, std::min(mainY, rows - 1));
    while ((int)altBuf_.size() > rows) {
        if (!alt_ || ((int)altBuf_.size() - 1 > cy_ && blank(altBuf_.back()))) {
            altBuf_.pop_back();
            continue;
        }
        altBuf_.erase(altBuf_.begin());
        cy_--;
    }
    while ((int)altBuf_.size() < rows) {
        VtLine l;
        l.cells.assign((size_t)cols, VtCell());
        altBuf_.push_back(l);
    }
    cols_ = cols;
    rows_ = rows;
    top_ = 0;
    bottom_ = rows_ - 1;
    tabs_.assign((size_t)cols_, false);
    for (int i = 8; i < cols_; i += 8) tabs_[(size_t)i] = true;
    wrapNext_ = false;
    saved_.x = std::min(saved_.x, cols_ - 1);
    savedAlt_.x = std::min(savedAlt_.x, cols_ - 1);
    savedAlt_.y = std::min(savedAlt_.y, rows_ - 1);
    clampCursor();
    version_++;
}

void Vt::clampCursor() {
    cx_ = std::max(0, std::min(cx_, cols_ - 1));
    cy_ = std::max(0, std::min(cy_, rows_ - 1));
}

void Vt::feed(const char* data, size_t n) {
    for (size_t i = 0; i < n; i++) byte((unsigned char)data[i]);
    version_++;
}

void Vt::byte(unsigned char b) {
    if (state_ == Osc || state_ == OscEsc || state_ == Str || state_ == StrEsc) {
        bool osc = state_ == Osc || state_ == OscEsc;
        if (state_ == OscEsc || state_ == StrEsc) {
            if (b == '\\') {
                if (osc) oscDispatch();
                state_ = Ground;
                return;
            }
            if (osc) osc_ += '\x1b';
            state_ = osc ? Osc : Str;
        }
        if (b == 0x07) {
            if (osc) oscDispatch();
            state_ = Ground;
            return;
        }
        if (b == 0x1b) {
            state_ = osc ? OscEsc : StrEsc;
            return;
        }
        if (b == 0x18 || b == 0x1a) {
            state_ = Ground;
            return;
        }
        if (osc && osc_.size() < 1 << 20) osc_ += (char)b;
        return;
    }
    if (utf8Need_ > 0) {
        if ((b & 0xC0) == 0x80) {
            utf8Cp_ = (utf8Cp_ << 6) | (b & 0x3F);
            if (--utf8Need_ == 0) print(utf8Cp_);
            return;
        }
        utf8Need_ = 0;
        print(0xFFFD);
    }
    if (b < 0x20 || b == 0x7F) {
        control(b);
        return;
    }
    switch (state_) {
        case Ground:
            if (b < 0x80) {
                print(b);
            } else if ((b & 0xE0) == 0xC0) {
                utf8Cp_ = b & 0x1F;
                utf8Need_ = 1;
            } else if ((b & 0xF0) == 0xE0) {
                utf8Cp_ = b & 0x0F;
                utf8Need_ = 2;
            } else if ((b & 0xF8) == 0xF0) {
                utf8Cp_ = b & 0x07;
                utf8Need_ = 3;
            } else {
                print(0xFFFD);
            }
            break;
        case Escape:
            if (b >= 0x20 && b <= 0x2F) {
                inter_ = std::string(1, (char)b);
                state_ = EscInter;
            } else {
                escDispatch(b);
            }
            break;
        case EscInter:
            if (b >= 0x20 && b <= 0x2F) {
                inter_ += (char)b;
            } else {
                if (inter_ == "#" && b == '8') {
                    for (auto& l : screen())
                        for (auto& c : l.cells) {
                            c = VtCell();
                            c.ch = 'E';
                        }
                }
                state_ = Ground;
            }
            break;
        case Csi:
            if (b >= '0' && b <= ';') {
                params_ += (char)(b == ':' ? ';' : b);
            } else if (b >= '<' && b <= '?') {
                if (params_.empty() && !prefix_)
                    prefix_ = (char)b;
            } else if (b >= 0x20 && b <= 0x2F) {
                inter_ += (char)b;
            } else if (b >= 0x40 && b <= 0x7E) {
                csiDispatch(b);
                state_ = Ground;
            } else {
                state_ = Ground;
            }
            break;
        default:
            state_ = Ground;
            break;
    }
}

void Vt::control(unsigned char b) {
    switch (b) {
        case 0x07: bell_ = true; break;
        case 0x08:
            if (wrapNext_)
                wrapNext_ = false;
            else if (cx_ > 0)
                cx_--;
            break;
        case 0x09: {
            wrapNext_ = false;
            int x = cx_ + 1;
            while (x < cols_ - 1 && !tabs_[(size_t)x]) x++;
            cx_ = std::min(x, cols_ - 1);
            break;
        }
        case 0x0A:
        case 0x0B:
        case 0x0C:
            lineFeed();
            if (lnm_) cx_ = 0;
            break;
        case 0x0D:
            cx_ = 0;
            wrapNext_ = false;
            break;
        case 0x18:
        case 0x1A: state_ = Ground; break;
        case 0x1B:
            state_ = Escape;
            inter_.clear();
            break;
        default: break;
    }
}

void Vt::print(uint32_t cp) {
    int w = charWidth(cp);
    auto& scr = screen();
    if (w == 0) return;
    if (wrapNext_) {
        if (autowrap_) {
            scr[(size_t)cy_].wrapped = true;
            cx_ = 0;
            lineFeed();
        }
        wrapNext_ = false;
    }
    if (w == 2 && cx_ >= cols_ - 1) {
        if (autowrap_) {
            scr[(size_t)cy_].cells[(size_t)cx_] = blankCell();
            scr[(size_t)cy_].wrapped = true;
            cx_ = 0;
            lineFeed();
        } else {
            return;
        }
    }
    auto& row = screen()[(size_t)cy_].cells;
    if (insert_) {
        for (int x = cols_ - 1; x >= cx_ + w; x--) row[(size_t)x] = row[(size_t)(x - w)];
    }
    if (row[(size_t)cx_].ch == 0 && cx_ > 0) row[(size_t)(cx_ - 1)] = blankCell();
    if (cx_ + w < cols_ && row[(size_t)(cx_ + w)].ch == 0) row[(size_t)(cx_ + w)] = blankCell();
    VtCell c;
    c.ch = cp;
    c.fg = fg_;
    c.bg = bg_;
    c.attr = (uint8_t)(attr_ | (link_ ? VtLink : 0));
    c.link = link_;
    row[(size_t)cx_] = c;
    if (w == 2) {
        VtCell tail = c;
        tail.ch = 0;
        row[(size_t)(cx_ + 1)] = tail;
    }
    lastChar_ = cp;
    cx_ += w;
    if (cx_ >= cols_) {
        cx_ = cols_ - 1;
        wrapNext_ = true;
    }
}

void Vt::lineFeed() {
    wrapNext_ = false;
    if (cy_ == bottom_)
        scrollUp(top_, bottom_, 1);
    else if (cy_ < rows_ - 1)
        cy_++;
}

void Vt::reverseIndex() {
    wrapNext_ = false;
    if (cy_ == top_)
        scrollDown(top_, bottom_, 1);
    else if (cy_ > 0)
        cy_--;
}

void Vt::scrollUp(int top, int bottom, int n) {
    auto& scr = screen();
    n = std::max(1, std::min(n, bottom - top + 1));
    for (int i = 0; i < n; i++) {
        if (!alt_ && top == 0) {
            scrollback_.push_back(scr[(size_t)top]);
            if (scrollback_.size() > maxScrollback_) scrollback_.pop_front();
        }
        scr.erase(scr.begin() + top);
        scr.insert(scr.begin() + bottom, blankLine());
    }
}

void Vt::scrollDown(int top, int bottom, int n) {
    auto& scr = screen();
    n = std::max(1, std::min(n, bottom - top + 1));
    for (int i = 0; i < n; i++) {
        scr.erase(scr.begin() + bottom);
        scr.insert(scr.begin() + top, blankLine());
    }
}

void Vt::eraseLine(int y, int from, int to) {
    if (y < 0 || y >= rows_) return;
    auto& row = screen()[(size_t)y];
    from = std::max(0, from);
    to = std::min(cols_, to);
    for (int x = from; x < to; x++) row.cells[(size_t)x] = blankCell();
    if (to >= cols_) row.wrapped = false;
}

void Vt::saveCursor() {
    Saved& s = alt_ ? savedAlt_ : saved_;
    s.x = cx_;
    s.y = cy_;
    s.fg = fg_;
    s.bg = bg_;
    s.attr = attr_;
    s.origin = origin_;
}

void Vt::restoreCursor() {
    Saved& s = alt_ ? savedAlt_ : saved_;
    cx_ = s.x;
    cy_ = s.y;
    fg_ = s.fg;
    bg_ = s.bg;
    attr_ = s.attr;
    origin_ = s.origin;
    wrapNext_ = false;
    clampCursor();
}

void Vt::setAlt(bool on, bool save, bool clear) {
    if (on == alt_) {
        if (on && clear)
            for (auto& l : altBuf_) l = blankLine();
        return;
    }
    if (on) {
        if (save) saveCursor();
        alt_ = true;
        if (clear)
            for (auto& l : altBuf_) l = blankLine();
    } else {
        alt_ = false;
        if (save) restoreCursor();
    }
    top_ = 0;
    bottom_ = rows_ - 1;
    wrapNext_ = false;
}

void Vt::escDispatch(unsigned char b) {
    state_ = Ground;
    switch (b) {
        case '[':
            state_ = Csi;
            params_.clear();
            inter_.clear();
            prefix_ = 0;
            break;
        case ']':
            state_ = Osc;
            osc_.clear();
            break;
        case 'P':
        case 'X':
        case '^':
        case '_': state_ = Str; break;
        case '7': saveCursor(); break;
        case '8': restoreCursor(); break;
        case 'D': lineFeed(); break;
        case 'E':
            cx_ = 0;
            lineFeed();
            break;
        case 'M': reverseIndex(); break;
        case 'H':
            if (cx_ < cols_) tabs_[(size_t)cx_] = true;
            break;
        case 'c':
            scrollback_.clear();
            reset();
            break;
        case '=':
        case '>':
        case '\\':
        default: break;
    }
}

std::vector<int> Vt::numbers() const {
    std::vector<int> out;
    std::string cur;
    bool any = false;
    for (char c : params_) {
        if (c == ';') {
            out.push_back(any ? atoi(cur.c_str()) : -1);
            cur.clear();
            any = false;
        } else {
            cur += c;
            any = true;
        }
    }
    if (any || !params_.empty()) out.push_back(any ? atoi(cur.c_str()) : -1);
    return out;
}

void Vt::csiDispatch(unsigned char f) {
    std::vector<int> p = numbers();
    auto arg = [&](size_t i, int def) {
        if (i >= p.size() || p[i] < 0) return def;
        return p[i];
    };
    auto n1 = [&](size_t i) { return std::max(1, arg(i, 1)); };
    auto& scr = screen();
    if (!inter_.empty()) {
        if (inter_ == "$" && f == 'p') {
            int mode = arg(0, 0);
            int st = 0;
            if (prefix_ == '?') {
                switch (mode) {
                    case 1: st = appCursor_ ? 1 : 2; break;
                    case 7: st = autowrap_ ? 1 : 2; break;
                    case 25: st = cursorOn_ ? 1 : 2; break;
                    case 1049:
                    case 1047:
                    case 47: st = alt_ ? 1 : 2; break;
                    case 2004: st = paste_ ? 1 : 2; break;
                    case 1000:
                    case 1002:
                    case 1003: st = mouse_ == mode ? 1 : 2; break;
                    case 1006: st = mouseSgr_ ? 1 : 2; break;
                    case 2026: st = syncOutput_ ? 1 : 2; break;
                    default: st = 0; break;
                }
                char buf[48];
                snprintf(buf, sizeof buf, "\x1b[?%d;%d$y", mode, st);
                replies_ += buf;
            } else {
                char buf[48];
                snprintf(buf, sizeof buf, "\x1b[%d;%d$y", mode, mode == 4 ? (insert_ ? 1 : 2) : 0);
                replies_ += buf;
            }
        } else if (inter_ == "!" && f == 'p') {
            fg_ = bg_ = kDefault;
            attr_ = 0;
            autowrap_ = true;
            origin_ = insert_ = false;
            cursorOn_ = true;
            appCursor_ = false;
            top_ = 0;
            bottom_ = rows_ - 1;
        }
        return;
    }
    if (prefix_ == '>' || prefix_ == '<' || prefix_ == '=') {
        if (prefix_ == '>' && f == 'c') replies_ += "\x1b[>0;10;1c";
        return;
    }
    if (prefix_ == '?' && f != 'h' && f != 'l' && f != 'n' && f != 'J' && f != 'K') {
        if (f == 'u') return;
        return;
    }
    switch (f) {
        case 'A':
            cy_ = std::max(cy_ >= top_ ? top_ : 0, cy_ - n1(0));
            wrapNext_ = false;
            break;
        case 'B':
        case 'e':
            cy_ = std::min(cy_ <= bottom_ ? bottom_ : rows_ - 1, cy_ + n1(0));
            wrapNext_ = false;
            break;
        case 'C':
        case 'a':
            cx_ = std::min(cols_ - 1, cx_ + n1(0));
            wrapNext_ = false;
            break;
        case 'D':
            cx_ = std::max(0, std::min(cx_, cols_ - 1) - n1(0));
            wrapNext_ = false;
            break;
        case 'E':
            cy_ = std::min(bottom_, cy_ + n1(0));
            cx_ = 0;
            wrapNext_ = false;
            break;
        case 'F':
            cy_ = std::max(top_, cy_ - n1(0));
            cx_ = 0;
            wrapNext_ = false;
            break;
        case 'G':
        case '`':
            cx_ = std::min(cols_ - 1, n1(0) - 1);
            wrapNext_ = false;
            break;
        case 'H':
        case 'f':
            cy_ = (origin_ ? top_ : 0) + n1(0) - 1;
            cx_ = n1(1) - 1;
            if (origin_) cy_ = std::min(cy_, bottom_);
            wrapNext_ = false;
            clampCursor();
            break;
        case 'd':
            cy_ = (origin_ ? top_ : 0) + n1(0) - 1;
            wrapNext_ = false;
            clampCursor();
            break;
        case 'I':
            for (int i = 0; i < n1(0); i++) control(0x09);
            break;
        case 'Z':
            for (int i = 0; i < n1(0); i++) {
                int x = cx_ - 1;
                while (x > 0 && !tabs_[(size_t)x]) x--;
                cx_ = std::max(0, x);
            }
            break;
        case 'g':
            if (arg(0, 0) == 0 && cx_ < cols_) tabs_[(size_t)cx_] = false;
            if (arg(0, 0) == 3) std::fill(tabs_.begin(), tabs_.end(), false);
            break;
        case 'J': {
            int m = arg(0, 0);
            int x = std::min(cx_, cols_ - 1);
            if (m == 0) {
                eraseLine(cy_, x, cols_);
                for (int y = cy_ + 1; y < rows_; y++) eraseLine(y, 0, cols_);
            } else if (m == 1) {
                for (int y = 0; y < cy_; y++) eraseLine(y, 0, cols_);
                eraseLine(cy_, 0, x + 1);
            } else if (m == 2) {
                for (int y = 0; y < rows_; y++) eraseLine(y, 0, cols_);
            } else if (m == 3) {
                if (!alt_) scrollback_.clear();
            }
            break;
        }
        case 'K': {
            int m = arg(0, 0);
            int x = std::min(cx_, cols_ - 1);
            if (m == 0)
                eraseLine(cy_, x, cols_);
            else if (m == 1)
                eraseLine(cy_, 0, x + 1);
            else
                eraseLine(cy_, 0, cols_);
            break;
        }
        case 'L':
            if (cy_ >= top_ && cy_ <= bottom_) scrollDown(cy_, bottom_, n1(0));
            cx_ = 0;
            wrapNext_ = false;
            break;
        case 'M':
            if (cy_ >= top_ && cy_ <= bottom_) {
                int n = std::max(1, std::min(n1(0), bottom_ - cy_ + 1));
                for (int i = 0; i < n; i++) {
                    scr.erase(scr.begin() + cy_);
                    scr.insert(scr.begin() + bottom_, blankLine());
                }
            }
            cx_ = 0;
            wrapNext_ = false;
            break;
        case 'P': {
            auto& row = scr[(size_t)cy_].cells;
            int x = std::min(cx_, cols_ - 1);
            int n = std::min(n1(0), cols_ - x);
            row.erase(row.begin() + x, row.begin() + x + n);
            row.insert(row.end(), (size_t)n, blankCell());
            wrapNext_ = false;
            break;
        }
        case '@': {
            auto& row = scr[(size_t)cy_].cells;
            int x = std::min(cx_, cols_ - 1);
            int n = std::min(n1(0), cols_ - x);
            row.insert(row.begin() + x, (size_t)n, blankCell());
            row.resize((size_t)cols_);
            wrapNext_ = false;
            break;
        }
        case 'X': {
            int x = std::min(cx_, cols_ - 1);
            eraseLine(cy_, x, x + n1(0));
            break;
        }
        case 'b':
            for (int i = 0; i < n1(0); i++) print(lastChar_);
            break;
        case 'S': scrollUp(top_, bottom_, n1(0)); break;
        case 'T': scrollDown(top_, bottom_, n1(0)); break;
        case 'm': sgr(p); break;
        case 'r': {
            int t = arg(0, 1) - 1, b = arg(1, rows_) - 1;
            if (t < 0) t = 0;
            if (b >= rows_ || b < 0) b = rows_ - 1;
            if (t < b) {
                top_ = t;
                bottom_ = b;
            }
            cx_ = 0;
            cy_ = origin_ ? top_ : 0;
            wrapNext_ = false;
            break;
        }
        case 's': saveCursor(); break;
        case 'u': restoreCursor(); break;
        case 'h':
        case 'l': setMode(p, f == 'h'); break;
        case 'n': {
            int m = arg(0, 0);
            char buf[48];
            if (m == 5) {
                replies_ += "\x1b[0n";
            } else if (m == 6) {
                int y = cy_ - (origin_ ? top_ : 0);
                snprintf(buf, sizeof buf, prefix_ == '?' ? "\x1b[?%d;%dR" : "\x1b[%d;%dR", y + 1, std::min(cx_, cols_ - 1) + 1);
                replies_ += buf;
            }
            break;
        }
        case 'c':
            if (arg(0, 0) == 0) replies_ += "\x1b[?62;22c";
            break;
        case 't': {
            int m = arg(0, 0);
            char buf[48];
            if (m == 18) {
                snprintf(buf, sizeof buf, "\x1b[8;%d;%dt", rows_, cols_);
                replies_ += buf;
            } else if (m == 14) {
                snprintf(buf, sizeof buf, "\x1b[4;%d;%dt", rows_ * 18, cols_ * 9);
                replies_ += buf;
            } else if (m == 16) {
                replies_ += "\x1b[6;18;9t";
            }
            break;
        }
        default: break;
    }
}

void Vt::setMode(const std::vector<int>& p, bool on) {
    std::vector<int> modes = p.empty() ? std::vector<int>{0} : p;
    for (int m : modes) {
        if (prefix_ == '?') {
            switch (m) {
                case 1: appCursor_ = on; break;
                case 6:
                    origin_ = on;
                    cx_ = 0;
                    cy_ = on ? top_ : 0;
                    break;
                case 7: autowrap_ = on; break;
                case 25: cursorOn_ = on; break;
                case 47:
                case 1047: setAlt(on, false, on && m == 1047); break;
                case 1048:
                    if (on)
                        saveCursor();
                    else
                        restoreCursor();
                    break;
                case 1049: setAlt(on, true, true); break;
                case 1000:
                case 1002:
                case 1003: mouse_ = on ? m : 0; break;
                case 1006: mouseSgr_ = on; break;
                case 2004: paste_ = on; break;
                case 2026: syncOutput_ = on; break;
                default: break;
            }
        } else {
            if (m == 4) insert_ = on;
            if (m == 20) lnm_ = on;
        }
    }
}

void Vt::sgr(const std::vector<int>& p) {
    if (p.empty()) {
        fg_ = bg_ = kDefault;
        attr_ = 0;
        return;
    }
    for (size_t i = 0; i < p.size(); i++) {
        int v = p[i] < 0 ? 0 : p[i];
        switch (v) {
            case 0:
                fg_ = bg_ = kDefault;
                attr_ = 0;
                break;
            case 1: attr_ |= VtBold; break;
            case 2: attr_ |= VtDim; break;
            case 3: attr_ |= VtItalic; break;
            case 4: attr_ |= VtUnderline; break;
            case 5:
            case 6: break;
            case 7: attr_ |= VtInverse; break;
            case 8: attr_ |= VtHidden; break;
            case 9: attr_ |= VtStrike; break;
            case 21: attr_ |= VtUnderline; break;
            case 22: attr_ &= (uint8_t)~(VtBold | VtDim); break;
            case 23: attr_ &= (uint8_t)~VtItalic; break;
            case 24: attr_ &= (uint8_t)~VtUnderline; break;
            case 27: attr_ &= (uint8_t)~VtInverse; break;
            case 28: attr_ &= (uint8_t)~VtHidden; break;
            case 29: attr_ &= (uint8_t)~VtStrike; break;
            case 39: fg_ = kDefault; break;
            case 49: bg_ = kDefault; break;
            case 38:
            case 48:
            case 58: {
                uint32_t col = kDefault;
                if (i + 1 < p.size() && p[i + 1] == 5 && i + 2 < p.size()) {
                    col = paletteColor(p[i + 2]);
                    i += 2;
                } else if (i + 1 < p.size() && p[i + 1] == 2) {
                    size_t base = i + 2;
                    if (p.size() >= base + 4 && p[base] < 0) base++;
                    if (base + 2 < p.size()) {
                        int r = std::max(0, std::min(255, p[base])), g = std::max(0, std::min(255, p[base + 1])),
                            b = std::max(0, std::min(255, p[base + 2]));
                        col = (uint32_t)(r << 16 | g << 8 | b);
                        i = base + 2;
                    } else {
                        i = p.size();
                    }
                } else {
                    i = p.size();
                }
                if (v == 38) fg_ = col;
                if (v == 48) bg_ = col;
                break;
            }
            default:
                if (v >= 30 && v <= 37) fg_ = paletteColor(v - 30);
                else if (v >= 40 && v <= 47) bg_ = paletteColor(v - 40);
                else if (v >= 90 && v <= 97) fg_ = paletteColor(v - 90 + 8);
                else if (v >= 100 && v <= 107) bg_ = paletteColor(v - 100 + 8);
                break;
        }
    }
}

void Vt::oscDispatch() {
    size_t semi = osc_.find(';');
    std::string code = semi == std::string::npos ? osc_ : osc_.substr(0, semi);
    std::string rest = semi == std::string::npos ? std::string() : osc_.substr(semi + 1);
    if (code == "0" || code == "2") {
        title_ = rest.substr(0, 200);
    } else if (code == "52") {
        size_t s2 = rest.find(';');
        std::string data = s2 == std::string::npos ? rest : rest.substr(s2 + 1);
        if (data != "?") {
            clip_ = base64Decode(data);
            clipReady_ = true;
        }
    } else if (code == "8") {
        size_t s2 = rest.find(';');
        std::string url = s2 == std::string::npos ? std::string() : rest.substr(s2 + 1);
        if (url.empty()) {
            link_ = 0;
        } else {
            uint16_t id = 0;
            for (size_t i = 0; i < links_.size(); i++)
                if (links_[i] == url) id = (uint16_t)(i + 1);
            if (!id) {
                if (links_.size() >= 4000) links_.erase(links_.begin());
                links_.push_back(url);
                id = (uint16_t)links_.size();
            }
            link_ = id;
        }
    } else if (code == "10" || code == "11" || code == "12") {
        if (rest == "?") {
            const char* col = code == "11" ? "rgb:0c0c/0c0c/0c0c" : "rgb:cccc/cccc/cccc";
            replies_ += "\x1b]" + code + ";" + col + "\x1b\\";
        }
    } else if (code == "777") {
        const std::string tag = "windroid-open;";
        if (rest.compare(0, tag.size(), tag) == 0) opens_.push_back(rest.substr(tag.size()));
    }
    osc_.clear();
}

}
