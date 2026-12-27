{ lib
, stdenv
, cmake
, makeWrapper
, addDriverRunpath
, curl
, dmidecode
, ffmpeg
, iproute2
, networkmanager
, pciutils
, pulseaudio
, wirelesstools
, wlr-randr
, xrandr
}:

stdenv.mkDerivation {
  pname = "binaryfetch";
  version = lib.fileContents ./VERSION;

  src = lib.cleanSource ../.;

  nativeBuildInputs = [ cmake makeWrapper addDriverRunpath ];

  # these paths do not exist on NixOS
  postPatch = ''
    substituteInPlace src/BinaryFetch/cpp/Linux/detailed/MemoryInfo.cpp \
      --replace-fail /usr/sbin/dmidecode ${dmidecode}/bin/dmidecode
  '';

  # CMakeLists.txt has no install() rule, so install by hand
  installPhase = ''
    runHook preInstall
    install -Dm755 bin/Release/BinaryFetch $out/bin/binaryfetch
    runHook postInstall
  '';

  # NVIDIA library lookup, then the tools the program calls at runtime
  postFixup = ''
    addDriverRunpath $out/bin/binaryfetch
    wrapProgram $out/bin/binaryfetch --prefix PATH : ${lib.makeBinPath [
      curl dmidecode ffmpeg iproute2 networkmanager pciutils
      pulseaudio wirelesstools wlr-randr xrandr
    ]}
  '';

  meta = {
    description = "Customizable system information fetch tool";
    homepage = "https://github.com/BinaryFetch-CLI/BinaryFetch";
    license = lib.licenses.mpl20;
    platforms = [ "x86_64-linux" ];
    mainProgram = "binaryfetch";
  };
}
