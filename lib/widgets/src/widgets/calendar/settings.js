// Calendar on the settings page: what the fields of widget.json cannot do.

return {
  // "Adresse testen": the display requests the address typed in (without
  // saving it), else the saved one. The address is never sent back.
  async test(url, signal, w) {
    const r = await api("api/calendar/test", { method: "POST", json: url ? { url } : {}, signal });
    if (r && r.ok) {
      const key = r.events === 0 ? "testNone" : r.events === 1 ? "testOne" : "testOk";
      return [t("calendar." + key, { n: r.events, days: r.days }), true];
    }
    if (r && r.error === "invalid") return [t(w.secret.check.message)];
    const key = "calendar.test_" + (r && r.error);
    return [t(TEXTS.de[key] ? key : "calendar.test_network")];
  },
};
