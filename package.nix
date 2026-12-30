{ lib
, stdenv
, makeWrapper
, makeDesktopItem
, copyDesktopItems
, winePackages
  # Not called "wine", or callPackage would fill in the stable 11.0.
, winePackage ? (if lib.versionAtLeast winePackages.stable.version "11.21" then winePackages.stable else winePackages.unstable)
, coreutils
, findutils
, gnugrep
, gnused
, libnotify
, p7zip
, util-linux
, xdotool
, xwayland
  # Where the game is kept, e.g. "$HOME/Games/War".
  # null: ~/.local/share/war
, gameFolder ? null
}:

let
  wrapperArgs = [
    "--set" "WAR_PACKAGED" "1"
    "--prefix" "PATH" ":" (lib.makeBinPath [
      winePackage coreutils findutils gnugrep gnused libnotify p7zip util-linux xdotool xwayland
    ])
  ] ++ lib.optionals (gameFolder != null) [
    # Double quotes, so that $HOME in it works.
    "--run" ''export WAR_DIR="''${WAR_DIR:-${gameFolder}}"''
  ];
in
stdenv.mkDerivation {
  pname = "war";
  version = "1.0.0";

  src = lib.fileset.toSource {
    root = ./.;
    fileset = lib.fileset.unions [ ./war ./icon.png ];
  };

  nativeBuildInputs = [ makeWrapper copyDesktopItems ];
  dontConfigure = true;
  dontBuild = true;

  desktopItems = [
    (makeDesktopItem {
      name = "war";
      desktopName = "War";
      comment = "Wus, hero or dead";
      exec = "war";
      icon = "war";
      categories = [ "Game" ];
      startupWMClass = "war3.exe";
    })
  ];

  installPhase = ''
    runHook preInstall
    install -Dm755 war $out/bin/war
    install -Dm644 icon.png $out/share/icons/hicolor/256x256/apps/war.png
    runHook postInstall
  '';

  postFixup = ''
    wrapProgram $out/bin/war ${lib.escapeShellArgs wrapperArgs}
  '';

  meta = {
    description = "Setup and launcher for War (2003) with Wine; the game itself is not included";
    homepage = "https://github.com/KaleniG/war";
    license = lib.licenses.mit;
    mainProgram = "war";
    platforms = [ "x86_64-linux" ];
  };
}
