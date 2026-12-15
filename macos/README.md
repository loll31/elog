# ELOG for macOS (menu bar app)

[English](#english) · [Français](#français)

## English

`ELOG.app` bundles the `elogd` server and controls it from an icon in the menu bar:
start / stop / restart the server, open ELOG in the browser, open the logbooks folder,
edit the configuration, view the server log, open at login. The **About ELOG** window shows the
original ELOG version the app is based on and the version (repository, branch or tag, commit) it was
built from, with links and a summary of the changes.

The interface is available in English, French, German, Japanese and Spanish, and follows
the language chosen in System Settings.

### Building

The app runs on macOS 15 or later, on Apple Silicon and Intel Macs. Requirements: a recent
Xcode (tested with Xcode 27) and git; no Apple developer account is needed.

**1. Get the sources.** The macOS app is not in the `master` branch (which mirrors the
original ELOG): clone a release tag or the `feature/macos-with-history` branch, with the
`mxml` submodule needed by elogd:

```sh
git clone --recursive --branch v3.1.6-824235bb_1 https://github.com/loll31/elog.git
cd elog/macos
```

(In an existing clone without the submodule: `git submodule update --init`.)

**2. Build OpenSSL**, once. OpenSSL (for HTTPS) is linked statically into elogd.
`build-openssl.sh` downloads it, checks its SHA-256 and builds it for Apple Silicon and Intel,
macOS 15+, in `build/openssl`. Without it, Homebrew's `openssl@3` is used, which only runs on
the architecture and macOS version of the build machine.

```sh
./build-openssl.sh
```

**3. Build the app**, in Xcode (`open ELOGMenu.xcodeproj`, then ⌘R) or from the command line:

```sh
xcodebuild -project ELOGMenu.xcodeproj -scheme ELOGMenu -configuration Release \
    -derivedDataPath build/xcode build
open build/xcode/Build/Products/Release/ELOG.app
```

This builds the app for the architecture of the Mac.

**Versions** have the form `<ELOG version>-<original ELOG commit>_<build number>`, for example
`3.1.6-824235bb_1`: ELOG 3.1.6, based on commit `824235bb` of the original ELOG, first release
on this commit (the build number starts again at 1 with a new original commit).
`tools/elog-version.sh` computes it from git; a commit without release tag gets the number of the next release (1 if there is none yet).

`./make-release.sh` (or `./make-release.sh 1` to choose the number) tags the current commit
`v3.1.6-824235bb_1` and builds the release files
in `build/release/3.1.6-824235bb_1`: the universal app in a disk image and in an installer
package (installs into `/Applications`), the complete sources (with the `mxml` submodule) and
their SHA-256 checksums. It refuses to run with uncommitted changes. When the tag is pushed,
GitHub Actions builds the RPM packages with the CMake packaging of ELOG and attaches them to the release (`tools/build-rpm.sh`,
`.github/workflows/rpm.yml`).

`ELOGMenu.xcodeproj` is included; it is generated from `project.yml` with
[XcodeGen](https://github.com/yonaskolb/XcodeGen) (`xcodegen generate`), which is only needed
after changing `project.yml` or adding source files.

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

### Version history

This version of ELOG can keep every version of the logbook entries, with the date and the user
of each change. It is enabled per logbook (or in `[global]`) with `Enable history = 1`.

- **History** in the menu of an entry lists its versions (creation, edits, restores,
  synchronizations). A version can be displayed as it was, and compared with the previous one,
  with the latest one, or with any other version (check two versions, then **Compare selected
  versions**): changed attributes and line by line difference of the text.
- **Restore this version**, on the page of a version, makes it the current content of the entry
  after a confirmation. Nothing is lost: the restore is recorded as a new version, so it can be
  undone the same way.
- **Deleted entries**, in the menu of the logbook list (administrators only), lists the deleted
  entries; each one can be displayed and restored with **Restore this entry**.
- Attachments removed from an entry are archived so that previous versions can still show them.
  An administrator can delete them from the history page (**Delete archived attachments**).
- Entries written before the history was enabled get their first version ("original version")
  when they are modified for the first time.

Who can do what:

| Action | Option | Default |
| --- | --- | --- |
| View the history, display and compare versions | `Show history = all \| admin` | all |
| Restore a version | `Restore history = all \| admin` | admin |
| View and restore deleted entries, delete archived attachments | (not configurable) | administrators |

With `Restore history = all`, restoring is an edit of the entry: a user who is not an
administrator also needs the right to edit it (`Edit` in `Menu commands`, `Allow Edit` /
`Deny Edit`, `Restrict edit` for the author only, `Restrict edit time`). Administrators can
always restore. Without a password file ELOG has no access control and all users count as
administrators. Details: `Version history` in the [configuration guide](../mkdocs/docs/config-editing.md#version-history).

The history of entry *n* is stored in `.history/n.hist` in the logbook directory; the logbook
files themselves are not changed.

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

---

ELOG © Stefan Ritt, Paul Scherrer Institut — GNU GPL v3.  
macOS app and changes of this version © Loll31 — GNU GPL v3.

## Français

`ELOG.app` embarque le serveur `elogd` et le pilote depuis une icône dans la barre de menu :
démarrer / arrêter / redémarrer le serveur, ouvrir ELOG dans le navigateur, ouvrir le dossier
des logbooks, modifier la configuration, consulter le journal du serveur, lancement à
l'ouverture de session. La fenêtre **À propos d'ELOG** indique la version d'ELOG d'origine sur
laquelle l'app est basée et la version (dépôt, branche ou tag, commit) à partir de laquelle elle a été
compilée, avec les liens et un résumé des modifications.

L'interface est disponible en anglais, français, allemand, japonais et espagnol, et suit la
langue choisie dans Réglages Système.

### Compilation

L'app fonctionne sur macOS 15 ou plus récent, sur les Mac Apple Silicon et Intel. Prérequis :
un Xcode récent (testé avec Xcode 27) et git ; aucun compte développeur Apple n'est nécessaire.

**1. Récupérer les sources.** L'app macOS n'est pas dans la branche `master` (copie de l'ELOG
d'origine) : cloner un tag de release ou la branche `feature/macos-with-history`, avec le
sous-module `mxml` dont elogd a besoin :

```sh
git clone --recursive --branch v3.1.6-824235bb_1 https://github.com/loll31/elog.git
cd elog/macos
```

(Dans un clone existant sans le sous-module : `git submodule update --init`.)

**2. Compiler OpenSSL**, une seule fois. OpenSSL (pour le HTTPS) est lié statiquement à elogd.
`build-openssl.sh` le télécharge, vérifie son empreinte SHA-256 et le compile pour Apple Silicon
et Intel, macOS 15+, dans `build/openssl`. Sans lui, l'`openssl@3` de Homebrew est utilisé, qui
ne fonctionne que sur l'architecture et la version de macOS de la machine de compilation.

```sh
./build-openssl.sh
```

**3. Compiler l'app**, dans Xcode (`open ELOGMenu.xcodeproj`, puis ⌘R) ou en ligne de commande :

```sh
xcodebuild -project ELOGMenu.xcodeproj -scheme ELOGMenu -configuration Release \
    -derivedDataPath build/xcode build
open build/xcode/Build/Products/Release/ELOG.app
```

L'app est alors compilée pour l'architecture du Mac.

Les **versions** ont la forme `<version ELOG>-<commit de l'ELOG d'origine>_<numéro de build>`, par
exemple `3.1.6-824235bb_1` : ELOG 3.1.6, basé sur le commit `824235bb` de l'ELOG d'origine,
première release sur ce commit (le numéro de build repart à 1 avec un nouveau commit d'origine).
`tools/elog-version.sh` la calcule à partir de git ; un commit sans tag de release prend le numéro de la prochaine release (1 s'il n'y en a pas encore).

`./make-release.sh` (ou `./make-release.sh 1` pour choisir le numéro) pose le tag
`v3.1.6-824235bb_1` sur le commit courant et produit les
fichiers de release dans `build/release/3.1.6-824235bb_1` : l'app universelle dans une image
disque et dans un paquet d'installation (installe dans `/Applications`), les sources complètes
(avec le sous-module `mxml`) et leurs empreintes SHA-256. Il refuse de tourner s'il y a des
modifications non commitées. Quand le tag est poussé, GitHub Actions compile les paquets RPM et
les ajoute à la release (`tools/build-rpm.sh` avec l'empaquetage CMake d'ELOG, `.github/workflows/rpm.yml`).

`ELOGMenu.xcodeproj` est fourni ; il est généré à partir de `project.yml` avec
[XcodeGen](https://github.com/yonaskolb/XcodeGen) (`xcodegen generate`), qui n'est nécessaire
qu'après une modification de `project.yml` ou l'ajout de fichiers source.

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

### Historique des versions

Cette version d'ELOG peut conserver toutes les versions des entrées des logbooks, avec la date
et l'utilisateur de chaque modification. Il s'active par logbook (ou dans `[global]`) avec
`Enable history = 1`.

- **Historique**, dans le menu d'une entrée, liste ses versions (création, modifications,
  restaurations, synchronisations). Une version peut être affichée telle qu'elle était, et
  comparée avec la précédente, avec la dernière ou avec n'importe quelle autre (cocher deux
  versions, puis **Comparer les versions sélectionnées**) : attributs modifiés et différences
  ligne par ligne du texte.
- **Restaurer cette version**, sur la page d'une version, en fait le contenu actuel de l'entrée
  après confirmation. Rien n'est perdu : la restauration est enregistrée comme une nouvelle
  version, et peut donc être annulée de la même façon.
- **Entrées supprimées**, dans le menu de la liste du logbook (administrateurs seulement), liste
  les entrées supprimées ; chacune peut être affichée et restaurée avec **Restaurer cette entrée**.
- Les pièces jointes retirées d'une entrée sont archivées pour que les versions précédentes
  puissent encore les afficher. Un administrateur peut les supprimer depuis la page de
  l'historique (**Supprimer les pièces jointes archivées**).
- Les entrées écrites avant l'activation de l'historique reçoivent leur première version
  (« version d'origine ») lors de leur première modification.

Qui peut faire quoi :

| Action | Option | Par défaut |
| --- | --- | --- |
| Voir l'historique, afficher et comparer les versions | `Show history = all \| admin` | all |
| Restaurer une version | `Restore history = all \| admin` | admin |
| Voir et restaurer les entrées supprimées, supprimer les pièces jointes archivées | (non configurable) | administrateurs |

Avec `Restore history = all`, restaurer revient à modifier l'entrée : un utilisateur qui n'est
pas administrateur doit aussi avoir le droit de la modifier (`Edit` dans `Menu commands`,
`Allow Edit` / `Deny Edit`, `Restrict edit` pour l'auteur seulement, `Restrict edit time`). Les
administrateurs peuvent toujours restaurer. Sans fichier de mots de passe, ELOG n'a pas de
contrôle d'accès et tous les utilisateurs sont considérés comme administrateurs. Détails :
`Version history` dans le [guide de configuration](../mkdocs/docs/config-editing.md#version-history) (en anglais).

L'historique de l'entrée *n* est enregistré dans `.history/n.hist` dans le dossier du logbook ;
les fichiers du logbook eux-mêmes ne sont pas modifiés.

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

---

ELOG © Stefan Ritt, Paul Scherrer Institut — GNU GPL v3.  
App macOS et modifications de cette version © Loll31 — GNU GPL v3.
