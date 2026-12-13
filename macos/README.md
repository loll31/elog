# ELOG for macOS (menu bar app)

[English](#english) · [Français](#français)

## English

`ELOG.app` bundles the `elogd` server and controls it from an icon in the menu bar:
start / stop / restart the server, open ELOG in the browser, open the logbooks folder,
edit the configuration, view the server log, open at login.

The interface is available in English, French, German, Japanese and Spanish, and follows
the language chosen in System Settings.

### Building

Requirements: Xcode, and OpenSSL for HTTPS support (`brew install openssl@3`). OpenSSL is
linked statically, so the resulting app does not depend on Homebrew.

```sh
cd macos
open ELOGMenu.xcodeproj        # then ⌘R
# or from the command line:
xcodebuild -project ELOGMenu.xcodeproj -scheme ELOGMenu -configuration Release build
```

`ELOGMenu.xcodeproj` is generated from `project.yml` (`xcodegen generate`).

The `build-elogd.sh` build phase compiles `elogd` from `../src` and copies the themes,
scripts, translations, SSL certificates, demo logbook and `elogd.cfg.example` into the app.

English is the source language. The French, German, Japanese and Spanish translations live
in the String Catalog `ELOGMenu/Localizable.xcstrings`.

### Files

| Item | Location |
| --- | --- |
| Default configuration | `~/Library/Application Support/ELOG/elogd.cfg` (created on first launch) |
| Logbooks | `~/Library/Application Support/ELOG/logbooks/` (or `Logbook dir` in the configuration) |
| Server log | `~/Library/Logs/ELOG/elogd.log` |
| Resources (themes, scripts…) | inside the app, unless `Resource dir` is set in the configuration |

The port (8080 in the example configuration), HTTPS (`SSL = 1`) and all other options are set
in `elogd.cfg`. Another configuration file (for example `/usr/local/elog/elogd.cfg`) can be
selected in the app settings.

`elogd` runs with the user's privileges and stops when the app quits. For a permanent server
independent of any login session, use the `elogd.plist` LaunchDaemon installed by CMake instead.

### HTTPS

The **HTTPS** section of the app settings turns HTTPS on or off (`SSL` option) and generates a
self-signed certificate for this Mac in `~/Library/Application Support/ELOG/ssl/` (RSA 2048,
valid 825 days, for `localhost`, `127.0.0.1` and the host name). The configuration then points
to it with `SSL certificate` and `SSL key`. **Trust in Keychain…** adds the certificate to the
login keychain (macOS asks for your password) so that Safari and Chrome accept it; Firefox has
its own certificate list. The certificate shipped with ELOG is only meant for testing: it has
expired and its private key is public.

## Français

`ELOG.app` embarque le serveur `elogd` et le pilote depuis une icône dans la barre de menu :
démarrer / arrêter / redémarrer le serveur, ouvrir ELOG dans le navigateur, ouvrir le dossier
des logbooks, modifier la configuration, consulter le journal du serveur, lancement à
l'ouverture de session.

L'interface est disponible en anglais, français, allemand, japonais et espagnol, et suit la
langue choisie dans Réglages Système.

### Compilation

Prérequis : Xcode, et OpenSSL pour le HTTPS (`brew install openssl@3`). OpenSSL est lié
statiquement : l'app obtenue ne dépend pas de Homebrew.

```sh
cd macos
open ELOGMenu.xcodeproj        # puis ⌘R
# ou en ligne de commande :
xcodebuild -project ELOGMenu.xcodeproj -scheme ELOGMenu -configuration Release build
```

`ELOGMenu.xcodeproj` est généré à partir de `project.yml` (`xcodegen generate`).

La phase de build `build-elogd.sh` compile `elogd` à partir de `../src` et copie dans l'app
les thèmes, scripts, traductions, certificats SSL, le logbook de démo et `elogd.cfg.example`.

L'anglais est la langue source. Les traductions française, allemande, japonaise et espagnole
se trouvent dans le String Catalog `ELOGMenu/Localizable.xcstrings`.

### Fichiers utilisés

| Élément | Emplacement |
| --- | --- |
| Configuration par défaut | `~/Library/Application Support/ELOG/elogd.cfg` (créée au premier lancement) |
| Logbooks | `~/Library/Application Support/ELOG/logbooks/` (ou `Logbook dir` dans la configuration) |
| Journal du serveur | `~/Library/Logs/ELOG/elogd.log` |
| Ressources (thèmes, scripts…) | dans l'app, sauf si `Resource dir` est défini dans la configuration |

Le port (8080 dans la configuration d'exemple), le HTTPS (`SSL = 1`) et les autres options se
règlent dans `elogd.cfg`. Un autre fichier de configuration (par exemple
`/usr/local/elog/elogd.cfg`) peut être choisi dans les réglages de l'app.

`elogd` tourne avec les droits de l'utilisateur et s'arrête quand on quitte l'app. Pour un
serveur permanent indépendant de toute session, utiliser plutôt le LaunchDaemon
`elogd.plist` installé par CMake.

### HTTPS

La section **HTTPS** des réglages de l'app active ou désactive le HTTPS (option `SSL`) et génère
un certificat auto-signé pour ce Mac dans `~/Library/Application Support/ELOG/ssl/` (RSA 2048,
valable 825 jours, pour `localhost`, `127.0.0.1` et le nom de la machine). La configuration y
fait alors référence avec `SSL certificate` et `SSL key`. **Approuver dans le trousseau…**
ajoute le certificat au trousseau de session (macOS demande ton mot de passe) pour que Safari et
Chrome l'acceptent ; Firefox a sa propre liste de certificats. Le certificat fourni avec ELOG ne
sert qu'aux tests : il a expiré et sa clé privée est publique.
