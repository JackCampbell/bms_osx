"""Derive routes and English OCR labels from the shipped default QML theme."""
import re

THEME = "ui/themes/default/"


def model(content):
    def theme(name):
        return content.read(THEME + name).decode("utf-8-sig")

    english = content.read("resource/crowbarcollective_english.txt").decode("utf-16")
    strings = {name: value for name, value in re.findall(
        r'^\s*"([^"]+)"\s+"((?:\\.|[^"\\])*)"', english, re.M
    )}
    groups = {}
    group = None
    for line in theme("l10n.qml").splitlines():
        if entry := re.match(r"\s+(\w+): Object.freeze\(\{", line):
            group = entry[1]
        if group and (entry := re.search(r'(\w+): getString\("#([^"]+)"\)', line)):
            if entry[2] in strings:
                groups.setdefault(group, {})[entry[1]] = strings[entry[2]]
    l10n = {}
    for group in ("labels", "values", "credits", "menus", "headers", "buttons", "multiplayer"):
        l10n.update(groups[group])
    l10n["quitTitle"] = groups["headers"]["quit"]
    routes = {}
    for route, body in re.findall(r'property Route (\w+): Route \{(.*?)\n    \}', theme("routes.qml"), re.S):
        fields = dict(re.findall(r'(path|qmlFile|destination): "([^"]+)"', body))
        if filename := fields.get("qmlFile"):
            qml = theme(filename)
            refs = re.findall(r'\b(labels|values|headers|buttons|menus)\.(\w+)', qml)
            fields["labels"] = list(dict.fromkeys(groups[group][key] for group, key in refs
                                                 if key in groups[group]))
        routes[route] = fields
    index = theme("routeview-index.qml")
    entries = re.findall(r'key: "(\w+)",\s*label: (buttons|menus)\.(\w+)', index)
    index_labels = {key: groups[group][value] for key, group, value in entries if value in groups[group]}
    modes = re.findall(r'label: values\.(\w+), value: "(MODE_\w+)"', theme("routeview-video.qml"))
    return {"routes": routes, "index": index_labels, "labels": l10n,
            "video_modes": {value: l10n[key] for key, value in modes},
            "achievements_progress": strings["BlackMesaUI_Achievements_OverallProgress"]}


def normalize(text):
    return re.sub(r"[^a-z0-9]", "", text.casefold())


def match(observations, label, *, contains=False):
    expected = normalize(label)
    matches = [o for o in observations if
               (expected in normalize(o["text"]) if contains else expected == normalize(o["text"]))]
    return max(matches, key=lambda o: o["confidence"], default=None)
