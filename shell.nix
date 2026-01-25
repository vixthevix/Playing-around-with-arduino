let
    nixpkgs = import <nixpkgs> {};
    avrpkgs = nixpkgs.pkgsCross.avr.buildPackages;
in
nixpkgs.mkShell {
    name="arduino-venv";

    buildInputs = [
        avrpkgs.gcc
        avrpkgs.binutils
        nixpkgs.avrdude
    ];

    shellHook = 
    ''
    echo avr virtual environment made
    avr-gcc --version
    avrdude --version
    '';
}
