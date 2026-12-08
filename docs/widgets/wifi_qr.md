# Wi-Fi QR code

A QR code that lets a phone join a Wi-Fi network: point the camera at it
and tap the hint. Below or beside it the name and the password for devices
without a camera. Widget ID `wifi_qr`. No data is fetched.

**Whoever can see the display can join this network.** Use your guest
network.

## Setting it up

1. On the settings page, put **WLAN-QR-Code** / **Wi-Fi QR code** into a
   column on the page **Layout**.
2. On its page enter the network name exactly as on the router (upper and
   lower case matter) and the password. Leave the password empty for an open
   network.
3. Save; the display restarts with the code.

The network is independent of the one the display itself uses.

The password is kept only in the device's protected storage: the settings
page never shows it, a backup of the settings does not contain it, and
resetting the settings deletes it. Over the USB cable,
`tools/inktavla_config.py wifi-qr-pass` stores it (`--clear` removes it).
It may contain spaces, but no umlauts or characters such as € or §, and it
is at most 64 characters long on the settings page. The code is made for
networks with WPA/WPA2 or WPA3 passwords and for open networks, not for
sign-in with a user name.

## The column

The widget fits in every column. In a narrow or medium column the code is in
the middle with name and password below; in a wide column (band + 2) the
code is on the left with the labelled values beside it.

A password is never shown cut off. With very long values the code gets
smaller (not below 3 pixels per square); if that is not enough in a narrow
column, the name or the password is left out. The code always contains both.

## Settings

```json
"widgets": {
  "wifi_qr": { "ssid": "Guest network", "show_password": false }
}
```

| Setting | Type | Default | Description |
|---|---|---|---|
| `ssid` | text, ≤ 32 bytes | none | Network name. Needed. |
| `show_ssid` | `true`, `false` | `true` | Show the name as text. |
| `show_password` | `true`, `false` | `true` | Show the password as text. The QR code contains it either way. |

The password is not a setting of this file. A `password`, `pass`, `psk` or
`wifi_password` under `widgets.wifi_qr` is reported and removed when the
file is saved.
