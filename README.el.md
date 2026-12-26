<div align="center">

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · **Ελληνικά**

<img src="media/logo.png" width="96" alt="">

# Ultimate Workspace Manager

**Ένα πρόγραμμα αντί για μια ντουζίνα μικρά: προφίλ για δουλειά, διάβασμα και παιχνίδια, καθαρό μικρόφωνο, προστασία των έργων σας, κείμενο από την οθόνη και δικό του νευρωνικό δίκτυο.**

![C++20](https://img.shields.io/badge/C%2B%2B20-6c6cf0?style=flat-square&labelColor=12121f)
![Qt 6 Quick](https://img.shields.io/badge/Qt_6-Quick-6c6cf0?style=flat-square&labelColor=12121f)
![libsodium](https://img.shields.io/badge/libsodium-6c6cf0?style=flat-square&labelColor=12121f)
![RNNoise](https://img.shields.io/badge/RNNoise-6c6cf0?style=flat-square&labelColor=12121f)
![Linux | Windows](https://img.shields.io/badge/Linux_|_Windows-6c6cf0?style=flat-square&labelColor=12121f)

<img src="media/el/demo.webp" width="100%" alt="">

<a href="media/el/demo.mp4">▶ Δείτε ολόκληρο το βίντεο</a>

**<a href="https://github.com/LoPHarp/Ultimate-Workspace-Manager/releases/latest">Λήψη για Linux ή Windows</a>** · <a href="https://lopharp.github.io/my-site/el/#/works/workspace-manager">Σελίδα του έργου</a>

</div>

## Προφίλ

Μία συντόμευση (`Ctrl+Alt+1…9`) ετοιμάζει τον υπολογιστή: ανοίγει όσα χρειάζονται, κλείνει ευγενικά τα υπόλοιπα, αλλάζει έξοδο ήχου, προρύθμιση μικροφώνου και κατάσταση στο Discord. Το χρώμα και το σχήμα στο κέντρο αλλάζουν μαζί με το προφίλ.

| Πίνακας: όλα τα εργαλεία σε μία οθόνη | Ήχος στούντιο |
| --- | --- |
| ![](media/el/deck.webp) | ![](media/el/sound.webp) |
| **Νευρωνικό εργαστήριο** | **Διαγνωστικά** |
| ![](media/el/neural.webp) | ![](media/el/diag.webp) |

<sub>Όλα τα δεδομένα στις εικόνες και στο βίντεο είναι φανταστικά.</sub>

## Τι περιέχει

| Εργαλείο | Τι κάνει |
| --- | --- |
| **Προφίλ** | Ανοίγει προγράμματα, φακέλους και τοπικούς διακομιστές. Το Smart Kill κλείνει ό,τι δεν είναι στη λίστα και δεν αγγίζει διεργασίες του συστήματος. |
| **Ήχος και μικρόφωνο** | Έξοδοι, ένταση ανά πρόγραμμα και εικονικό μικρόφωνο με αφαίρεση θορύβου, gate, equalizer και compressor. Ένα κουμπί το ρυθμίζει ακούγοντας τη φωνή σας. |
| **Κατάσταση Discord** | Όποιο κείμενο, κουμπί και χρονόμετρο στο Rich Presence. |
| **Σημειωματάριο** | Το `Ctrl+Alt+Space` βάζει μια ημιδιαφανή σημείωση πάνω από όλα. |
| **Συνένωση κώδικα** | Τα επιλεγμένα αρχεία γίνονται ένα κείμενο με δέντρο στην αρχή. |
| **Πρόχειρο** | Διορθώνει κείμενο από PDF και τερματικά. Οι κωδικοί δεν μπαίνουν στο ιστορικό. |
| **Βοήθεια κώδικα** | Επιλέξτε `std::lower_bound`, μια regex ή γραμμή cron και δείτε μια κάρτα, χωρίς διαδίκτυο. |
| **Άμεσος υπολογισμός** | Επιλέξτε `150 usd in uah` και η απάντηση παίρνει τη θέση του. |
| **Φύλακας Git** | Ώρες χωρίς commit; Ένα αντίγραφο της δουλειάς πάει σε κρυφό ref, ο κλάδος μένει ως έχει. |
| **Λήψεις** | Ταξινομεί με κανόνες, δείχνει πρώτα το σχέδιο, αναιρεί. |
| **Θήκη αρχείων** | Σύρετε ένα αρχείο στην άκρη της οθόνης και βγάλτε το σε άλλο πρόγραμμα. |
| **CipherSort** | Ταξινομεί και κρυπτογραφεί λίστες, συμβατό με το [CipherSort](https://github.com/LoPHarp/CipherSort). |
| **Κείμενο από την οθόνη** | Πλαισιώστε ένα μέρος της οθόνης και πάρτε κείμενο. Ένα chat συναλλαγών γίνεται πίνακας με τιμές. |
| **Ενημερώσεις** | dnf, apt, pacman, zypper, flatpak, snap, npm, pipx και winget με ένα κουμπί. |
| **Νευρωνικό εργαστήριο** | Δίκτυο γραμμένο από το μηδέν μαθαίνει μπροστά σας, άλλο διαβάζει ψηφία. Chat με τοπικό μοντέλο μέσω Ollama. |
| **Διαγνωστικά** | Επεξεργαστής, μνήμη, δίκτυο, δίσκοι και ημερολόγιο. |

## Λήψη και εκτέλεση

Πάρτε το αρχείο για το σύστημά σας από την [τελευταία έκδοση](https://github.com/LoPHarp/Ultimate-Workspace-Manager/releases/latest), αποσυμπιέστε και εκτελέστε το `start.sh` (Linux) ή το `WorkspaceManager.exe` (Windows). Δεν εγκαθίσταται τίποτα, το Qt είναι μέσα. Το Linux χρειάζεται Ubuntu 24.04, Fedora 39 ή νεότερο. Για κείμενο από την οθόνη εγκαταστήστε το Tesseract (`sudo apt install tesseract-ocr`). Το πρόγραμμα μιλά ρωσικά, ουκρανικά και αγγλικά.

## Μεταγλώττιση

Fedora (χρειάζεται Qt 6.5 ή νεότερο):

```
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtshadertools-devel \
    libsodium-devel pulseaudio-libs-devel libXtst-devel rnnoise-devel tesseract
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
build/src/uwm
```

## Πώς είναι φτιαγμένο

- C++20 και Qt 6 Quick, χωρίς web view. Το σχήμα στην αρχική οθόνη είναι shader.
- Οι συντομεύσεις περνούν από το KDE, άρα δουλεύουν σε Wayland και X11.
- Το νευρωνικό δίκτυο και η αλυσίδα του μικροφώνου γράφτηκαν για αυτό το πρόγραμμα· ο θόρυβος αφαιρείται με το RNNoise.
- Οι λίστες κρυπτογραφούνται με Argon2id και XChaCha20-Poly1305 (libsodium). Δεν έγινε εξωτερικός έλεγχος.
- Μόνο του συνδέεται στο διαδίκτυο μόνο για ισοτιμίες και τη λίστα ενημερώσεων.

## Windows

Ο κώδικας μεταγλωττίζεται και στα Windows, όπου [κάθε αλλαγή ελέγχεται](.github/workflows/windows.yml). Δεν έχει χρησιμοποιηθεί ακόμη σε πραγματικό υπολογιστή με Windows: [τι ελέγχθηκε](docs/WINDOWS.md).

## Μέρη και άδειες

Qt (LGPL 3), libsodium (ISC), RNNoise (BSD), αρχεία γλωσσών Tesseract (Apache 2.0), γραμματοσειρές Russo One, Onest, JetBrains Mono (OFL 1.1), εικονίδια Phosphor (MIT). Τα ψηφία από το σύνολο MNIST.
