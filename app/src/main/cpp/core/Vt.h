#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace wd {

enum VtAttr : uint8_t {
    VtBold = 1,
    VtDim = 2,
    VtItalic = 4,
    VtUnderline = 8,
    VtInverse = 16,
    VtHidden = 32,
    VtStrike = 64,
    VtLink = 128
};

struct VtCell {
    uint32_t ch = ' ';
    uint32_t fg = 0xFFFFFFFFu;
    uint32_t bg = 0xFFFFFFFFu;
    uint8_t attr = 0;
    uint16_t link = 0;
};

struct VtLine {
    std::vector<VtCell> cells;
    bool wrapped = false;
};

class Vt {
public:
    static constexpr uint32_t kDefault = 0xFFFFFFFFu;

    Vt(int cols = 80, int rows = 24);
    void resize(int cols, int rows);
    void feed(const char* data, size_t n);
    void reset();

    int cols() const { return cols_; }
    int rows() const { return rows_; }
    int cursorX() const { return std::min(cx_, cols_ - 1); }
    int cursorY() const { return cy_; }
    bool cursorVisible() const { return cursorOn_; }
    bool altScreen() const { return alt_; }
    bool appCursor() const { return appCursor_; }
    bool bracketedPaste() const { return paste_; }
    int mouseMode() const { return mouse_; }
    bool mouseSgr() const { return mouseSgr_; }
    const std::string& title() const { return title_; }

    int scrollbackSize() const { return (int)scrollback_.size(); }
    const VtLine& line(int index) const;
    const std::string& linkUrl(uint16_t id) const;

    std::string takeReplies();
    std::vector<std::string> takeOpenRequests();
    bool takeClipboard(std::string& text);
    bool takeBell();
    uint64_t version() const { return version_; }

    static int charWidth(uint32_t cp);
    static uint32_t paletteColor(int index);

private:
    struct Saved {
        int x = 0, y = 0;
        uint32_t fg = kDefault, bg = kDefault;
        uint8_t attr = 0;
        bool origin = false;
    };
    enum State { Ground, Escape, EscInter, Csi, Osc, OscEsc, Str, StrEsc };

    int cols_, rows_;
    std::vector<VtLine> main_, altBuf_;
    std::deque<VtLine> scrollback_;
    size_t maxScrollback_ = 5000;
    bool alt_ = false;
    int cx_ = 0, cy_ = 0;
    bool wrapNext_ = false;
    int top_ = 0, bottom_ = 0;
    uint32_t fg_ = kDefault, bg_ = kDefault;
    uint8_t attr_ = 0;
    uint16_t link_ = 0;
    Saved saved_, savedAlt_;
    bool autowrap_ = true, origin_ = false, insert_ = false, lnm_ = false;
    bool cursorOn_ = true, appCursor_ = false, paste_ = false;
    int mouse_ = 0;
    bool mouseSgr_ = false;
    bool syncOutput_ = false;
    std::vector<bool> tabs_;
    State state_ = Ground;
    std::string params_;
    char prefix_ = 0;
    std::string inter_;
    std::string osc_;
    uint32_t utf8Cp_ = 0;
    int utf8Need_ = 0;
    uint32_t lastChar_ = ' ';
    std::string title_;
    std::string replies_;
    std::vector<std::string> opens_;
    std::string clip_;
    bool clipReady_ = false;
    bool bell_ = false;
    std::vector<std::string> links_;
    uint64_t version_ = 0;

    std::vector<VtLine>& screen() { return alt_ ? altBuf_ : main_; }
    VtLine blankLine() const;
    VtCell blankCell() const;
    void byte(unsigned char b);
    void control(unsigned char b);
    void print(uint32_t cp);
    void escDispatch(unsigned char b);
    void csiDispatch(unsigned char f);
    void oscDispatch();
    void sgr(const std::vector<int>& p);
    void setMode(const std::vector<int>& p, bool on);
    void lineFeed();
    void reverseIndex();
    void scrollUp(int top, int bottom, int n);
    void scrollDown(int top, int bottom, int n);
    void eraseLine(int y, int from, int to);
    void clampCursor();
    void setAlt(bool on, bool saveCursor, bool clear);
    void saveCursor();
    void restoreCursor();
    std::vector<int> numbers() const;
};

}
