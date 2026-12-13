# ELOG for macOS (menu bar app)

[English](#english) · [Français](#français)

## English

`ELOG.app` bundles the `elogd` server and controls it from an icon in the menu bar:
start / stop / restart the server, open ELOG in the browser, open the logbooks folder,
edit the configuration, view the server log, open at login. The **About ELOG** window shows the
original ELOG version the app is based on and the version (repository, branch, commit) it was
built from, with links and a summary of the changes.

The interface is available in English, French, German, Japanese and Spanish, and follows
the language chosen in System Settings.

### Building

The app runs on macOS 15 or later, on Apple Silicon and Intel Macs. Requirements: Xcode.
OpenSSL (for HTTPS) is linked statically: `build-openssl.sh` builds a universal OpenSSL for
macOS 15+ in `build/openssl` (otherwise Homebrew's `openssl@3` is used, which only runs on
the architecture and macOS version of the build machine).

```sh
cd macos
./build-openssl.sh             # once
open ELOGMenu.xcodeproj        # then ⌘R
# or from the command line:
xcodebuild -project ELOGMenu.xcodeproj -scheme ELOGMenu -configuration Release build
```

`./make-release.sh 3.1.6-mac.1` builds the release files in `build/release/3.1.6-mac.1`: the
universal app in a disk image and in an installer package (installs into `/Applications`), the
complete sources (with the `mxml` submodule) and their SHA-256 checksums.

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

### Server options

The **Server Options** tab sets elogd command line options: log level (`-v`), no keep-alive
(`-k`), shell commands (`-x`), listen interface (`-n`, `127.0.0.1` keeps ELOG local to the Mac)
and further options. Options the app cannot run elogd with are ignored, with the reason shown in
the settings and in the server log: `-D` (the server would detach), `-c`, `-s`, `-f` (set by the
app), `-p`, `-d` (set `Port` and `Logbook dir` in the configuration file) and the options that
perform a single task and exit (`-m`, `-M`, `-C`, `-t`, `-T`, `-h`, `-l`).

### Directory authentication

The embedded elogd supports `Authentication = LDAP`, `Kerberos` and `PAM` (see the ELOG
configuration guide). LDAP, Kerberos and PAM are part of macOS, so they add no dependency.

- **LDAP**: login with directory accounts (OpenLDAP, Active Directory). Tested against a public
  test directory.
- **Kerberos**: login against a Kerberos realm (`Kerberos Realm`, or the default realm of
  `/etc/krb5.conf`), for example an Active Directory domain.
- **PAM**: login with the macOS accounts of this Mac (or the directory it is bound to). macOS
  denies unknown PAM services, so an administrator has to create the `elogd` service once:
  `sudo cp /etc/pam.d/checkpw /etc/pam.d/elogd`.

## Français

`ELOG.app` embarque le serveur `elogd` et le pilote depuis une icône dans la barre de menu :
démarrer / arrêter / redémarrer le serveur, ouvrir ELOG dans le navigateur, ouvrir le dossier
des logbooks, modifier la configuration, consulter le journal du serveur, lancement à
l'ouverture de session. La fenêtre **À propos d'ELOG** indique la version d'ELOG d'origine sur
laquelle l'app est basée et la version (dépôt, branche, commit) à partir de laquelle elle a été
compilée, avec les liens et un résumé des modifications.

L'interface est disponible en anglais, français, allemand, japonais et espagnol, et suit la
langue choisie dans Réglages Système.

### Compilation

L'app fonctionne sur macOS 15 ou plus récent, sur les Mac Apple Silicon et Intel. Prérequis :
Xcode. OpenSSL (pour le HTTPS) est lié statiquement : `build-openssl.sh` compile un OpenSSL
universel pour macOS 15+ dans `build/openssl` (sinon l'`openssl@3` de Homebrew est utilisé, qui
ne fonctionne que sur l'architecture et la version de macOS de la machine de compilation).

```sh
cd macos
./build-openssl.sh             # une fois
open ELOGMenu.xcodeproj        # puis ⌘R
# ou en ligne de commande :
xcodebuild -project ELOGMenu.xcodeproj -scheme ELOGMenu -configuration Release build
```

`./make-release.sh 3.1.6-mac.1` produit les fichiers de release dans `build/release/3.1.6-mac.1` :
l'app universelle dans une image disque et dans un paquet d'installation (installe dans
`/Applications`), les sources complètes (avec le sous-module `mxml`) et leurs empreintes SHA-256.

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

### Options du serveur

L'onglet **Options du serveur** règle les options de ligne de commande d'elogd : niveau de
journal (`-v`), keep-alive désactivé (`-k`), commandes shell (`-x`), interface d'écoute (`-n`,
`127.0.0.1` limite ELOG à ce Mac) et options supplémentaires. Les options avec lesquelles l'app ne
peut pas faire tourner elogd sont ignorées, avec la raison affichée dans les réglages et dans le
journal du serveur : `-D` (le serveur se détacherait), `-c`, `-s`, `-f` (définies par l'app), `-p`,
`-d` (régler `Port` et `Logbook dir` dans la configuration) et les options qui effectuent une
seule tâche puis s'arrêtent (`-m`, `-M`, `-C`, `-t`, `-T`, `-h`, `-l`).

### Authentification par annuaire

Le elogd embarqué gère `Authentication = LDAP`, `Kerberos` et `PAM` (voir le guide de
configuration d'ELOG). LDAP, Kerberos et PAM font partie de macOS : aucune dépendance ajoutée.

- **LDAP** : connexion avec les comptes d'un annuaire (OpenLDAP, Active Directory). Testé avec un
  annuaire public de test.
- **Kerberos** : connexion auprès d'un royaume Kerberos (`Kerberos Realm`, ou le royaume par
  défaut de `/etc/krb5.conf`), par exemple un domaine Active Directory.
- **PAM** : connexion avec les comptes macOS de ce Mac (ou de l'annuaire auquel il est relié).
  macOS refuse les services PAM inconnus : un administrateur doit créer une fois le service
  `elogd` : `sudo cp /etc/pam.d/checkpw /etc/pam.d/elogd`.
