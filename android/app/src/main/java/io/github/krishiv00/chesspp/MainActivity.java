package io.github.krishiv00.chesspp;

import android.app.Dialog;
import android.app.NativeActivity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.graphics.Rect;
import android.graphics.drawable.ColorDrawable;
import android.os.Bundle;
import android.text.Editable;
import android.text.InputFilter;
import android.text.InputType;
import android.text.TextWatcher;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.PopupWindow;

import java.nio.charset.StandardCharsets;

public class MainActivity extends NativeActivity {
    private volatile int[] insets = {0, 0, 0, 0};
    private volatile int keyboardHeight;
    private volatile String boxText;

    private Dialog box;
    private PopupWindow keyboardProbe;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);

        final View decor = getWindow().getDecorView();

        int flags = View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION;

        if (getResources().getBoolean(R.bool.dark_bar_icons)) {
            flags |= View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR | View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR;
        }

        decor.setSystemUiVisibility(flags);

        decor.setOnApplyWindowInsetsListener((view, applied) -> {
            readInsets(applied);
            return view.onApplyWindowInsets(applied);
        });

        decor.post(this::watchKeyboard);
    }

    @Override
    protected void onDestroy() {
        closeBox();

        if (keyboardProbe != null) keyboardProbe.dismiss();

        super.onDestroy();
    }

    private void readInsets(WindowInsets applied) {
        insets = new int[] {
            applied.getSystemWindowInsetLeft(), applied.getSystemWindowInsetTop(),
            applied.getSystemWindowInsetRight(), applied.getSystemWindowInsetBottom()
        };
    }

    private void watchKeyboard() {
        if (isFinishing()) return;

        final View probe = new View(this);

        keyboardProbe = new PopupWindow(probe, 0, ViewGroup.LayoutParams.MATCH_PARENT);
        keyboardProbe.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
        keyboardProbe.setInputMethodMode(PopupWindow.INPUT_METHOD_NEEDED);

        probe.getViewTreeObserver().addOnGlobalLayoutListener(() -> {
            final Rect visible = new Rect();
            probe.getWindowVisibleDisplayFrame(visible);

            final DisplayMetrics screen = new DisplayMetrics();
            getWindowManager().getDefaultDisplay().getRealMetrics(screen);

            final int covered = screen.heightPixels - visible.bottom;
            keyboardHeight = covered > screen.heightPixels * 3 / 20 ? covered : 0;
        });

        keyboardProbe.showAtLocation(getWindow().getDecorView(), Gravity.NO_GRAVITY, 0, 0);
    }

    public int[] insets() {
        return insets;
    }

    public int keyboardHeight() {
        return keyboardHeight;
    }

    public byte[] clipboard() {
        final ClipboardManager manager = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
        final ClipData clip = manager.getPrimaryClip();

        if (clip == null || clip.getItemCount() == 0) return new byte[0];

        final CharSequence text = clip.getItemAt(0).coerceToText(this);

        return text == null ? new byte[0] : text.toString().getBytes(StandardCharsets.UTF_8);
    }

    public void setClipboard(byte[] utf8) {
        final String text = new String(utf8, StandardCharsets.UTF_8);
        final ClipboardManager manager = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);

        manager.setPrimaryClip(ClipData.newPlainText("Chess++", text));
    }

    public void share(byte[] utf8) {
        final Intent send = new Intent(Intent.ACTION_SEND);
        send.setType("text/plain");
        send.putExtra(Intent.EXTRA_TEXT, new String(utf8, StandardCharsets.UTF_8));

        runOnUiThread(() -> startActivity(Intent.createChooser(send, null)));
    }

    public void openTextBox(int x, int y, int width, int height, byte[] utf8, boolean multiline, int maxLength) {
        final String initial = new String(utf8, StandardCharsets.UTF_8);
        boxText = initial;

        runOnUiThread(() -> {
            dismissBox();

            final Dialog dialog = new Dialog(this, R.style.TextBox);
            dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
            dialog.setCanceledOnTouchOutside(false);

            final EditText edit = new EditText(this);
            edit.setInputType(InputType.TYPE_CLASS_TEXT | (multiline ? InputType.TYPE_TEXT_FLAG_MULTI_LINE : 0));
            edit.setImeOptions(EditorInfo.IME_FLAG_NO_EXTRACT_UI | (multiline ? 0 : EditorInfo.IME_ACTION_DONE));
            edit.setFilters(new InputFilter[] {new InputFilter.LengthFilter(maxLength)});
            edit.setTextColor(getColor(R.color.text_box_text));
            edit.setBackgroundColor(getColor(R.color.text_box_background));
            edit.setGravity(multiline ? Gravity.TOP | Gravity.START : Gravity.CENTER_VERTICAL | Gravity.START);

            final int pad = Math.round(12 * getResources().getDisplayMetrics().density);
            edit.setPadding(pad, pad / 2, pad, pad / 2);
            edit.setText(initial);
            edit.setSelection(edit.length());

            edit.addTextChangedListener(new TextWatcher() {
                @Override public void beforeTextChanged(CharSequence s, int start, int count, int after) {}
                @Override public void onTextChanged(CharSequence s, int start, int before, int count) {}

                @Override
                public void afterTextChanged(Editable text) {
                    if (box == dialog) boxText = text.toString();
                }
            });

            edit.setOnEditorActionListener((view, action, event) -> {
                if (action != EditorInfo.IME_ACTION_DONE) return false;

                closeBox();
                return true;
            });

            dialog.setContentView(edit, new ViewGroup.LayoutParams(width, height));
            dialog.setOnCancelListener(cancelled -> {
                if (box == dialog) boxText = null;
            });

            final Window window = dialog.getWindow();
            window.setBackgroundDrawable(new ColorDrawable(0));
            window.clearFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
            window.addFlags(WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS);
            window.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_NOTHING
                | WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);

            box = dialog;
            dialog.show();
            place(x, y, width, height);

            edit.requestFocus();

            edit.getViewTreeObserver().addOnWindowFocusChangeListener(focused -> {
                if (focused && box == dialog) edit.post(() -> showKeyboard(edit));
            });
            if (edit.hasWindowFocus()) edit.post(() -> showKeyboard(edit));
        });
    }

    private void showKeyboard(View view) {
        ((InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE))
            .showSoftInput(view, InputMethodManager.SHOW_IMPLICIT);
    }

    public void moveTextBox(int x, int y, int width, int height) {
        runOnUiThread(() -> place(x, y, width, height));
    }

    public byte[] textBoxText() {
        final String text = boxText;

        return text == null ? null : text.getBytes(StandardCharsets.UTF_8);
    }

    public void closeTextBox() {
        boxText = null;
        runOnUiThread(this::dismissBox);
    }

    private void closeBox() {
        boxText = null;
        dismissBox();
    }

    private void dismissBox() {
        final Dialog open = box;
        box = null;

        if (open != null) open.dismiss();
    }

    private void place(int x, int y, int width, int height) {
        if (box == null) return;

        final Window window = box.getWindow();
        final WindowManager.LayoutParams params = window.getAttributes();

        params.gravity = Gravity.TOP | Gravity.LEFT;
        params.x = x;
        params.y = y;
        params.width = width;
        params.height = height;

        window.setAttributes(params);
    }
}
