// texts.inc
//
// Every user-visible string of the application, in English and Spanish.
// This file is included twice with GLAB_TEXT defined differently: once by
// i18n.h to build the Text enum and once by i18n.cpp to build the two tables.
// To add a language, add a column here and a table in i18n.cpp.
//
// GLAB_TEXT(identifier, English, Spanish)
// Placeholders {0}, {1}, ... are replaced by app::format().

// ---- Tray menu and notifications --------------------------------------------
GLAB_TEXT(kMenuCurrentProfile, L"Current profile: {0}", L"Perfil actual: {0}")
GLAB_TEXT(kProfileNone, L"(none)", L"(ninguno)")
GLAB_TEXT(kMenuSettings, L"Settings…", L"Ajustes…")
GLAB_TEXT(kMenuPause, L"Pause monitoring", L"Pausar vigilancia")
GLAB_TEXT(kMenuApplyNow, L"Apply now", L"Aplicar ahora")
GLAB_TEXT(kMenuWebConfig, L"Keyboard web configuration…", L"Configuración web del teclado…")
GLAB_TEXT(kMenuAutostart, L"Start with Windows", L"Iniciar con Windows")
GLAB_TEXT(kMenuAbout, L"About glab…", L"Acerca de glab…")
GLAB_TEXT(kMenuExit, L"Exit", L"Salir")
GLAB_TEXT(kTrayTooltip, L"glab - profile: {0}", L"glab - perfil: {0}")
GLAB_TEXT(kNotifyProfile, L"Profile: {0}", L"Perfil: {0}")
GLAB_TEXT(kNotifyImported, L"Profiles and lighting imported from the keyboard.",
          L"Perfiles e iluminación importados del teclado.")
GLAB_TEXT(kNotifyConnectKeyboard,
          L"Connect the keyboard so glab can import its profiles and lighting. Until then glab will not change anything.",
          L"Conecta el teclado para que glab importe sus perfiles y su iluminación. Hasta entonces glab no cambiará nada.")

// ---- Errors ------------------------------------------------------------------
GLAB_TEXT(kErrKeyboardNotFound, L"The selected keyboard was not found. Check that it is connected.",
          L"No se encuentra el teclado seleccionado. Comprueba que está conectado.")
GLAB_TEXT(kErrKeyboardBusy,
          L"The keyboard cannot be opened: another program is using it (for example the web configuration page).",
          L"No se puede abrir el teclado: otro programa lo está usando (por ejemplo, la web de configuración).")
GLAB_TEXT(kErrSwitchProfile, L"Could not switch the keyboard profile.", L"No se pudo cambiar el perfil del teclado.")
GLAB_TEXT(kErrSendColors, L"Could not send the key colors.", L"No se pudieron enviar los colores de las teclas.")
GLAB_TEXT(kErrSendLighting, L"Could not send the lighting settings.",
          L"No se pudieron enviar los ajustes de iluminación.")
GLAB_TEXT(kErrReadLighting, L"The keyboard did not answer the lighting read request.",
          L"El teclado no respondió a la lectura de la iluminación.")
GLAB_TEXT(kErrReadNames, L"Could not read the profile names from the keyboard.",
          L"No se pudieron leer los nombres de los perfiles del teclado.")
GLAB_TEXT(kErrPollRange, L"The check interval must be between {0} and {1} ms.",
          L"El intervalo de comprobación debe estar entre {0} y {1} ms.")
GLAB_TEXT(kErrUrlScheme, L"The web configuration address must start with http:// or https://.",
          L"La dirección de la web de configuración debe empezar por http:// o https://.")

// ---- Default profile names ---------------------------------------------------
GLAB_TEXT(kDefaultProfileDesktop, L"Desktop", L"Escritorio")
GLAB_TEXT(kDefaultProfileName, L"Profile {0}", L"Perfil {0}")

// ---- Settings window ---------------------------------------------------------
GLAB_TEXT(kSettingsTitle, L"glab - Settings", L"glab - Ajustes")
GLAB_TEXT(kLabelProfile, L"Profile:", L"Perfil:")
GLAB_TEXT(kButtonReadNames, L"Read names", L"Leer nombres")
GLAB_TEXT(kLabelName, L"Name:", L"Nombre:")
GLAB_TEXT(kLabelPollInterval, L"Check for games every", L"Comprobar juegos cada")
GLAB_TEXT(kUnitMilliseconds, L"ms", L"ms")
GLAB_TEXT(kGroupGames, L"Games that activate this profile", L"Juegos que activan este perfil")
GLAB_TEXT(kGroupIdle, L"Idle profile (no game running)", L"Perfil de reposo (sin juego abierto)")
GLAB_TEXT(kButtonAddRunning, L"Add running program…", L"Añadir abierto…")
GLAB_TEXT(kButtonBrowse, L"Browse…", L"Examinar…")
GLAB_TEXT(kButtonRemove, L"Remove", L"Quitar")
GLAB_TEXT(kGroupLighting, L"Lighting", L"Iluminación")
GLAB_TEXT(kLabelBrightness, L"Brightness", L"Brillo")
GLAB_TEXT(kLabelSpeed, L"Speed", L"Velocidad")
GLAB_TEXT(kLabelMode, L"Light mode", L"Modo de luz")
GLAB_TEXT(kButtonBaseColor, L"Base color…", L"Color de fondo…")
GLAB_TEXT(kHintBaseColor, L"Keys without their own color", L"Teclas sin color propio")
GLAB_TEXT(kButtonBrushColor, L"Brush color…", L"Color del pincel…")
GLAB_TEXT(kHintBrushColor, L"For painting keys", L"Para pintar teclas")
GLAB_TEXT(kCheckPerKeyColors, L"Per-key colors (otherwise untouched)", L"Colores por tecla (si no, no se tocan)")
GLAB_TEXT(kHintPainting,
          L"Click or drag over the keys to paint them with the brush. Right-click removes a key's own color "
          L"(thick border = own color).",
          L"Haz clic o arrastra sobre las teclas para pintarlas con el pincel. Clic derecho: quitar el color propio "
          L"de la tecla (borde grueso = color propio).")
GLAB_TEXT(kButtonPaintAll, L"Paint all with the brush", L"Pintar todas con el pincel")
GLAB_TEXT(kButtonClearAll, L"Clear own colors", L"Quitar colores propios")
GLAB_TEXT(kButtonReadLighting, L"Read keyboard lighting", L"Leer luz del teclado")
GLAB_TEXT(kLabelWebUrl, L"Keyboard web configuration address", L"Dirección de la web de configuración del teclado")
GLAB_TEXT(kButtonDefault, L"Default", L"Por defecto")
GLAB_TEXT(kLabelKeyboard, L"Keyboard: {0}   [{1}:{2}, interface {3}]", L"Teclado: {0}   [{1}:{2}, interfaz {3}]")
GLAB_TEXT(kButtonChooseKeyboard, L"Choose another keyboard…", L"Elegir otro teclado…")
GLAB_TEXT(kButtonTest, L"Test on keyboard", L"Probar en el teclado")
GLAB_TEXT(kButtonWebConfig, L"G-Lab web configuration…", L"Configuración web de G-Lab…")
GLAB_TEXT(kLabelLanguage, L"Language:", L"Idioma:")
GLAB_TEXT(kLanguageAuto, L"Automatic (system)", L"Automático (sistema)")
GLAB_TEXT(kLanguageEnglish, L"English", L"English")
GLAB_TEXT(kLanguageSpanish, L"Español", L"Español")
GLAB_TEXT(kButtonSave, L"Save", L"Guardar")
GLAB_TEXT(kButtonCancel, L"Cancel", L"Cancelar")
GLAB_TEXT(kButtonOk, L"OK", L"Aceptar")

// ---- Labels drawn on the on-screen keys (only the ones that differ) ------------
GLAB_TEXT(kKeySpace, L"Space", L"Espacio")
GLAB_TEXT(kKeyBackspace, L"Bksp", L"Retroc.")
GLAB_TEXT(kKeyDelete, L"Del", L"Supr")
GLAB_TEXT(kKeyInsert, L"Ins", L"Ins")
GLAB_TEXT(kKeyEnter, L"Enter", L"Intro")
GLAB_TEXT(kKeyShift, L"Shift", L"Mayús")
GLAB_TEXT(kKeyCaps, L"Caps", L"Bloq")

// ---- Running-program picker ----------------------------------------------------
GLAB_TEXT(kPickerTitle, L"Choose a running program", L"Elegir programa abierto")
GLAB_TEXT(kPickerHelp, L"Open the game and press Refresh. Programs that have an open window are listed.",
          L"Abre el juego y pulsa Actualizar. Se muestran los programas que tienen una ventana abierta.")
GLAB_TEXT(kPickerShowAll, L"Show all processes", L"Mostrar todos los procesos")
GLAB_TEXT(kButtonRefresh, L"Refresh", L"Actualizar")
GLAB_TEXT(kButtonAdd, L"Add", L"Añadir")
GLAB_TEXT(kFilterPrograms, L"Programs (*.exe)", L"Programas (*.exe)")

// ---- Keyboard picker -----------------------------------------------------------
GLAB_TEXT(kDevicePickerTitle, L"Choose keyboard", L"Elegir teclado")
GLAB_TEXT(kDevicePickerHelp,
          L"Devices with a configuration interface. Choose your keyboard and press “Check compatibility”: only a "
          L"device that answers like the G-Lab Keyz Elite 400 HE can be used.",
          L"Dispositivos con interfaz de configuración. Elige tu teclado y pulsa «Comprobar compatibilidad»: solo se "
          L"puede usar uno que responda como el G-Lab Keyz Elite 400 HE.")
GLAB_TEXT(kDeviceShowAll, L"Show all HID devices (mice, gamepads…)", L"Mostrar todos los dispositivos HID (ratones, mandos…)")
GLAB_TEXT(kDeviceHint,
          L"If your keyboard is not listed, plug it in and press Refresh. Even if it answers, its key layout may differ "
          L"from the reference keyboard.",
          L"Si tu teclado no aparece, conéctalo y pulsa Actualizar. Aunque responda, la disposición de teclas puede ser "
          L"distinta de la del teclado de referencia.")
GLAB_TEXT(kButtonCheckCompat, L"Check compatibility", L"Comprobar compatibilidad")
GLAB_TEXT(kButtonUseThis, L"Use this", L"Usar este")
GLAB_TEXT(kDeviceRow, L"{0}   [{1}:{2}, interface {3}]", L"{0}   [{1}:{2}, interfaz {3}]")
GLAB_TEXT(kDeviceUnnamed, L"Unnamed device", L"Dispositivo sin nombre")
GLAB_TEXT(kDeviceUnnamedKeyboard, L"Unnamed keyboard", L"Teclado sin nombre")
GLAB_TEXT(kProbeWarning,
          L"To find out whether this device speaks the same protocol as the G-Lab Keyz Elite 400 HE, a single read "
          L"packet (05 01 00 00) will be sent to it.\n\nIf the device uses a different protocol it might interpret the "
          L"packet as one of its own commands, and it cannot be guaranteed to have no effect. Only do this with a "
          L"keyboard of your own.\n\nContinue?",
          L"Para saber si este dispositivo habla el mismo protocolo que el G-Lab Keyz Elite 400 HE, se le enviará un "
          L"único paquete de lectura (05 01 00 00).\n\nSi el dispositivo usa otro protocolo, podría interpretarlo como "
          L"un comando suyo, y no se puede garantizar que no tenga ningún efecto. Hazlo solo con un teclado tuyo.\n\n"
          L"¿Continuar?")
GLAB_TEXT(kProbeCompatible,
          L"The device answers like the reference keyboard, so you can use it.\n\nNote: the key layout and the colors "
          L"may not match your model. If keys light up in the wrong places, your keyboard's key map is different.",
          L"El dispositivo responde como el teclado de referencia, así que puedes usarlo.\n\nAviso: la disposición de "
          L"las teclas y los colores podrían no coincidir con tu modelo. Si ves colores en teclas que no son, el mapa "
          L"de tu teclado es distinto.")
GLAB_TEXT(kProbeFailed, L"The device did not answer as expected ({0}). It cannot be used with glab.",
          L"El dispositivo no respondió como se esperaba ({0}). No se puede usar con glab.")
GLAB_TEXT(kProbeReasonNotFound, L"not found", L"no encontrado")
GLAB_TEXT(kProbeReasonBusy, L"it could not be opened", L"no se pudo abrir")
GLAB_TEXT(kProbeReasonNoResponse, L"it does not answer like the reference keyboard",
          L"no responde como el teclado de referencia")

// ---- Opening the manufacturer's web page ----------------------------------------
GLAB_TEXT(kWebIntro,
          L"The keyboard's web configuration page uses WebHID, a feature only Chrome and Edge (and other "
          L"Chromium-based browsers) provide. Chrome or Edge is recommended.",
          L"La web de configuración del teclado usa WebHID, una función que solo ofrecen Chrome y Edge (y otros "
          L"navegadores basados en Chromium). Se recomienda usar Chrome o Edge.")
GLAB_TEXT(kWebOpensIn, L"It will open in: {0}.", L"Se abrirá en: {0}.")
GLAB_TEXT(kWebMayNotWork, L"The page may not work in that browser.", L"Es posible que la web no funcione en ese navegador.")
GLAB_TEXT(kWebBusyNote,
          L"While the page has the keyboard open, glab cannot switch profiles, and the page only supports one tab at "
          L"a time.",
          L"Mientras la web tenga el teclado abierto, glab no podrá cambiar de perfil, y la web solo admite una "
          L"pestaña a la vez.")
GLAB_TEXT(kWebAskOpen, L"Open it now?", L"¿Abrirla ahora?")
GLAB_TEXT(kBrowserDefault, L"your default browser", L"tu navegador predeterminado")

// ---- About window -----------------------------------------------------------------
GLAB_TEXT(kAboutTitle, L"About glab", L"Acerca de glab")
GLAB_TEXT(kAboutDescription,
          L"Automatic keyboard profile and lighting switching for the G-Lab Keyz Elite 400 HE: glab watches which "
          L"games are running and applies the profile and the lighting you chose for each one.",
          L"Cambio automático de perfil e iluminación para el G-Lab Keyz Elite 400 HE: glab vigila qué juegos están "
          L"abiertos y aplica el perfil y la iluminación que hayas elegido para cada uno.")
GLAB_TEXT(kAboutVersion, L"Version {0} (built {1})", L"Versión {0} (compilada el {1})")
GLAB_TEXT(kAboutAuthor, L"Author: {0}", L"Autor: {0}")
GLAB_TEXT(kAboutContact, L"Contact: {0}", L"Contacto: {0}")
GLAB_TEXT(kAboutProject, L"Project page: {0}", L"Página del proyecto: {0}")
GLAB_TEXT(kAboutLicense, L"Released under the MIT License.", L"Publicado bajo la licencia MIT.")
GLAB_TEXT(kAboutVibeCoding,
          L"Made with vibe coding: the code was written by an AI, Claude (Anthropic, model Claude Sonnet 5.5, medium "
          L"effort), not by hand.",
          L"Hecho con vibe coding: el código lo ha escrito una IA, Claude (Anthropic, modelo Claude Sonnet 5.5, esfuerzo "
          L"medio), no a mano.")
GLAB_TEXT(kAboutDisclaimer,
          L"Unofficial project, not affiliated with G-Lab. The keyboard protocol was reverse engineered; use it at "
          L"your own risk.",
          L"Proyecto no oficial, sin relación con G-Lab. El protocolo del teclado se obtuvo por ingeniería inversa; "
          L"úsalo bajo tu responsabilidad.")
