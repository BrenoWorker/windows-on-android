package com.brenoworker.windroid;

import android.app.Activity;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Path;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.PopupWindow;

final class CursorOverlay {

    static final int ARROW = 0;
    static final int TEXT = 1;
    static final int RESIZE_NWSE = 2;
    static final int RESIZE_WE = 3;
    static final int RESIZE_NS = 4;
    static final int MOVE = 5;
    static final int HAND = 6;

    private final Activity activity;
    private final float density;
    private CursorView view;
    private PopupWindow popup;
    private boolean visible;
    private float x = -1000, y = -1000;
    private int shape = ARROW;
    private float size = 1f;
    private boolean black;
    private int nativeX = Integer.MIN_VALUE, nativeY = Integer.MIN_VALUE;
    private boolean movedElsewhere;
    private final int[] origin = new int[2];

    CursorOverlay(Activity activity) {
        this.activity = activity;
        density = activity.getResources().getDisplayMetrics().density;
    }

    void fromNative(String spec) {
        String[] p = spec.trim().split(" ");
        if (p.length < 6) return;
        try {
            boolean vis = p[0].equals("1");
            int nx = Integer.parseInt(p[1]);
            int ny = Integer.parseInt(p[2]);
            int sh = Integer.parseInt(p[3]);
            int sz = Integer.parseInt(p[4]);
            boolean bl = p[5].equals("1");
            visible = vis;
            size = sz <= 0 ? 1f : sz == 1 ? 1.3f : sz == 2 ? 1.6f : 2.1f;
            black = bl;
            if (nx != nativeX || ny != nativeY || !movedElsewhere) {
                x = nx;
                y = ny;
                shape = sh;
                movedElsewhere = false;
            }
            nativeX = nx;
            nativeY = ny;
            refresh();
        } catch (NumberFormatException ignored) {
            return;
        }
    }

    void fromScreen(float rawX, float rawY, int newShape) {
        if (!visible) return;
        if (view != null) view.getLocationOnScreen(origin);
        x = rawX - origin[0];
        y = rawY - origin[1];
        shape = newShape;
        movedElsewhere = true;
        refresh();
    }

    void dismiss() {
        if (popup != null && popup.isShowing()) popup.dismiss();
        popup = null;
        view = null;
    }

    private void refresh() {
        if (!visible) {
            if (view != null) view.invalidate();
            return;
        }
        ensure();
        if (view != null) view.invalidate();
    }

    private void ensure() {
        if (popup != null && popup.isShowing()) return;
        View decor = activity.getWindow().getDecorView();
        if (decor.getWindowToken() == null) return;
        if (view == null) view = new CursorView(activity);
        popup = new PopupWindow(view, ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT, false);
        popup.setTouchable(false);
        popup.setFocusable(false);
        popup.setOutsideTouchable(false);
        popup.setClippingEnabled(false);
        popup.setAnimationStyle(0);
        popup.setInputMethodMode(PopupWindow.INPUT_METHOD_NOT_NEEDED);
        popup.setWindowLayoutType(WindowManager.LayoutParams.TYPE_APPLICATION_ABOVE_SUB_PANEL);
        try {
            popup.showAtLocation(decor, Gravity.NO_GRAVITY, 0, 0);
        } catch (RuntimeException e) {
            popup = null;
        }
    }

    private final class CursorView extends View {
        private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint edge = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path path = new Path();

        CursorView(Context c) {
            super(c);
            setWillNotDraw(false);
            edge.setStyle(Paint.Style.STROKE);
            edge.setStrokeJoin(Paint.Join.MITER);
            fill.setStyle(Paint.Style.FILL);
        }

        @Override
        protected void onDraw(Canvas canvas) {
            if (!visible) return;
            float u = density * size;
            int inside = black ? Color.BLACK : Color.WHITE;
            int outline = black ? Color.WHITE : Color.BLACK;
            fill.setColor(inside);
            edge.setColor(outline);
            edge.setStrokeWidth(Math.max(1f, u));
            canvas.save();
            canvas.translate(x, y);
            switch (shape) {
                case TEXT: drawText(canvas, u); break;
                case RESIZE_NWSE: drawDouble(canvas, u, 45); break;
                case RESIZE_WE: drawDouble(canvas, u, 0); break;
                case RESIZE_NS: drawDouble(canvas, u, 90); break;
                case MOVE:
                    drawDouble(canvas, u, 0);
                    drawDouble(canvas, u, 90);
                    break;
                default: drawArrow(canvas, u); break;
            }
            canvas.restore();
        }

        private void drawArrow(Canvas c, float u) {
            path.reset();
            path.moveTo(0, 0);
            path.lineTo(0, 17 * u);
            path.lineTo(4 * u, 13 * u);
            path.lineTo(7.2f * u, 19.6f * u);
            path.lineTo(10 * u, 18.4f * u);
            path.lineTo(6.9f * u, 11.9f * u);
            path.lineTo(12 * u, 11.9f * u);
            path.close();
            c.drawPath(path, fill);
            c.drawPath(path, edge);
        }

        private void drawText(Canvas c, float u) {
            float h = 9 * u, w = 3 * u, t = Math.max(1f, u);
            path.reset();
            path.addRect(-w, -h - t, -t * 0.5f, -h, Path.Direction.CW);
            path.addRect(t * 0.5f, -h - t, w, -h, Path.Direction.CW);
            path.addRect(-t * 0.5f, -h, t * 0.5f, h, Path.Direction.CW);
            path.addRect(-w, h, -t * 0.5f, h + t, Path.Direction.CW);
            path.addRect(t * 0.5f, h, w, h + t, Path.Direction.CW);
            Paint p = new Paint(edge);
            p.setStrokeWidth(Math.max(1f, u * 1.4f));
            c.drawPath(path, p);
            c.drawPath(path, fill);
        }

        private void drawDouble(Canvas c, float u, float angle) {
            c.save();
            c.rotate(angle);
            float l = 10 * u, head = 4.5f * u, shaft = 1.3f * u;
            path.reset();
            path.moveTo(-l, 0);
            path.lineTo(-l + head, -head);
            path.lineTo(-l + head, -shaft);
            path.lineTo(l - head, -shaft);
            path.lineTo(l - head, -head);
            path.lineTo(l, 0);
            path.lineTo(l - head, head);
            path.lineTo(l - head, shaft);
            path.lineTo(-l + head, shaft);
            path.lineTo(-l + head, head);
            path.close();
            c.drawPath(path, fill);
            c.drawPath(path, edge);
            c.restore();
        }
    }
}
