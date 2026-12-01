/*
 * keys.inc - translate GVM1 key codes into editable ASCII. The Cardputer
 * sends lowercase letters, ASCII punctuation, and its own digit codes.
 * Arrow, Enter, Tab, Esc, Ctrl+1/3/4/5 (Help) are handled as control keys.
 */
int ui_key_to_ascii(int key)
{
    if (key >= 32) if (key < 127) return key;
    if (key == 59) return ';';
    if (key == 44) return ',';
    if (key == 46) return '.';
    if (key == 47) return '/';
    return 0;
}
