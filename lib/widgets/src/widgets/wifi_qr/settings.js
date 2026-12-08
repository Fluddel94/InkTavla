// Wi-Fi QR code on the settings page: the line on the overview. Only the
// network name is needed (without a password the network is open).

return {
  needsSetup: (w) => !w.input("ssid").value.trim(),
  summary(w) {
    const name = w.input("ssid").value.trim();
    if (!name) return [w.page.provider, t("wifi_qr.noName")];
    return [short(name), t(w.secret.states[w.hasSecret() ? "set" : "unset"])];
  },
};
