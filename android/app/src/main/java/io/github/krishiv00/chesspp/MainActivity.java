package io.github.krishiv00.chesspp;

import android.app.Dialog;
import android.app.NativeActivity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.graphics.Rect;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.wifi.WifiManager;
import android.os.Bundle;
import android.text.Editable;
import android.text.InputFilter;
import android.text.InputType;
import android.text.TextWatcher;
import android.util.DisplayMetrics;
import android.util.TypedValue;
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

    private static final long FRAME_MS = 32;

    private volatile boolean boxShown;

    private Dialog box;
    private WifiManager.MulticastLock lanLock;
    private int[] wanted = {0, 0, 0, 0};
    private final int[] corrected = {0, 0};
    private int attempts;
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
            applied.getSystemWindowInsetRight(), applied.getStableInsetBottom()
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

    public synchronized void setLanVisible(boolean visible) {
        if (lanLock == null) {
            final WifiManager wifi = (WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE);
            if (wifi == null) return;

            lanLock = wifi.createMulticastLock("chesspp");
            lanLock.setReferenceCounted(false);
        }

        if (visible) lanLock.acquire();
        else if (lanLock.isHeld()) lanLock.release();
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

    public void openTextBox(int x, int y, int width, int height, byte[] utf8, byte[] hint,
                            boolean multiline, int maxLength, int[] look) {
        final String initial = new String(utf8, StandardCharsets.UTF_8);
        final String placeholder = new String(hint, StandardCharsets.UTF_8);
        boxText = initial;
        boxShown = false;

        runOnUiThread(() -> {
            dismissBox();

            final Dialog dialog = new Dialog(this, R.style.TextBox);
            dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
            dialog.setCanceledOnTouchOutside(false);

            final EditText edit = new EditText(this);
            edit.setInputType(InputType.TYPE_CLASS_TEXT | (multiline ? InputType.TYPE_TEXT_FLAG_MULTI_LINE : 0));
            edit.setImeOptions(EditorInfo.IME_FLAG_NO_EXTRACT_UI | (multiline ? 0 : EditorInfo.IME_ACTION_DONE));
            edit.setFilters(new InputFilter[] {new InputFilter.LengthFilter(maxLength)});

            final GradientDrawable shape = new GradientDrawable();
            shape.setColor(look[5]);
            shape.setCornerRadius(look[3]);
            shape.setStroke(look[4], look[6]);
            edit.setBackground(shape);
            edit.setPadding(look[1], look[2], look[1], look[2]);
            edit.setTextSize(TypedValue.COMPLEX_UNIT_PX, look[0]);
            edit.setTextColor(look[7]);
            edit.setHint(placeholder);
            edit.setHintTextColor(look[8]);
            edit.setIncludeFontPadding(false);
            edit.setMinWidth(0);
            edit.setMinHeight(0);
            edit.setMinimumWidth(0);
            edit.setMinimumHeight(0);
            edit.setGravity(multiline ? Gravity.TOP | Gravity.START : Gravity.CENTER_VERTICAL | Gravity.START);

            try {
                edit.setTypeface(Typeface.createFromAsset(getAssets(), "Fonts/UI.ttf"));
            } catch (RuntimeException missing) {}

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
                if (box == dialog) {
                    boxText = null;
                    boxShown = false;
                }
            });

            final Window window = dialog.getWindow();
            window.clearFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
            window.addFlags(WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS);
            window.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_NOTHING
                | WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);
            window.getDecorView().setPadding(0, 0, 0, 0);

            box = dialog;
            wanted = new int[] {x, y, width, height};
            corrected[0] = corrected[1] = 0;
            dialog.show();
            place();

            edit.setAlpha(0f);
            edit.postDelayed(() -> align(dialog), FRAME_MS);

            edit.requestFocus();

            edit.getViewTreeObserver().addOnWindowFocusChangeListener(focused -> {
                if (focused && box == dialog) edit.post(() -> showKeyboard(edit));
            });
            if (edit.hasWindowFocus()) edit.post(() -> showKeyboard(edit));
        });
    }

    private void align(Dialog dialog) {
        if (box != dialog) return;

        final View edit = dialog.findViewById(android.R.id.content);
        final View field = ((ViewGroup) edit).getChildAt(0);

        final int[] actual = new int[2], origin = new int[2];
        field.getLocationOnScreen(actual);
        getWindow().getDecorView().getLocationOnScreen(origin);

        final int offX = origin[0] + wanted[0] - actual[0], offY = origin[1] + wanted[1] - actual[1];

        if ((offX != 0 || offY != 0) && ++attempts <= 4) {
            corrected[0] += offX;
            corrected[1] += offY;
            place();
            field.postDelayed(() -> align(dialog), FRAME_MS);
            return;
        }

        field.setAlpha(1f);
        boxShown = true;
    }

    private void showKeyboard(View view) {
        ((InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE))
            .showSoftInput(view, InputMethodManager.SHOW_IMPLICIT);
    }

    public boolean textBoxShown() {
        return boxShown;
    }

    public void moveTextBox(int x, int y, int width, int height) {
        runOnUiThread(() -> {
            wanted = new int[] {x, y, width, height};
            attempts = 0;
            place();

            final Dialog open = box;
            if (open != null) getWindow().getDecorView().postDelayed(() -> align(open), FRAME_MS);
        });
    }

    public byte[] textBoxText() {
        final String text = boxText;

        return text == null ? null : text.getBytes(StandardCharsets.UTF_8);
    }

    public void closeTextBox() {
        boxText = null;
        boxShown = false;
        runOnUiThread(this::dismissBox);
    }

    private void closeBox() {
        boxText = null;
        boxShown = false;
        dismissBox();
    }

    private void dismissBox() {
        final Dialog open = box;
        box = null;
        attempts = 0;

        if (open != null) open.dismiss();
    }

    private void place() {
        if (box == null) return;

        final Window window = box.getWindow();
        final WindowManager.LayoutParams params = window.getAttributes();

        params.gravity = Gravity.TOP | Gravity.LEFT;
        params.x = wanted[0] + corrected[0];
        params.y = wanted[1] + corrected[1];
        params.width = wanted[2];
        params.height = wanted[3];
        params.windowAnimations = 0;

        window.setLayout(wanted[2], wanted[3]);
        window.setAttributes(params);

        final ViewGroup content = (ViewGroup) box.findViewById(android.R.id.content);
        final View field = content.getChildAt(0);
        final ViewGroup.LayoutParams size = field.getLayoutParams();

        size.width = wanted[2];
        size.height = wanted[3];
        field.setLayoutParams(size);
    }
}
