{
  inputs = {
    nixgl.url = "github:nix-community/nixGL";
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";
  };

  outputs = {nixpkgs, ...} @ inputs: let
    system = "x86_64-linux";
    pkgs = import nixpkgs {
      inherit system;
      overlays = [
        inputs.nixgl.overlay
      ];
    };
  in {
    packages.${system}.default = let
      raylib-web = pkgs.stdenv.mkDerivation {
        name = "raylib-web";
        src = pkgs.fetchFromGitHub {
          owner = "raysan5";
          repo = "raylib";
          rev = "284d9ddd890664ea3d7210f768a10292e3bd9399";
          hash = "sha256-LMA0HJYYcgSMGxcNSxZ90aKMvEOf/wifs8Xo25xENyc=";
        };
        buildPhase = ''
          export PATH=${pkgs.emscripten}/bin:$PATH
              emcc -c src/rcore.c -Os -Wall -DPLATFORM_WEB -DGRAPHICS_API_OPENGL_ES2
              emcc -c src/rshapes.c -Os -Wall -DPLATFORM_WEB -DGRAPHICS_API_OPENGL_ES2
              emcc -c src/rtextures.c -Os -Wall -DPLATFORM_WEB -DGRAPHICS_API_OPENGL_ES2
              emcc -c src/rtext.c -Os -Wall -DPLATFORM_WEB -DGRAPHICS_API_OPENGL_ES2
              emcc -c src/rmodels.c -Os -Wall -DPLATFORM_WEB -DGRAPHICS_API_OPENGL_ES2
              emcc -c src/utils.c -Os -Wall -DPLATFORM_WEB
              emcc -c src/raudio.c -Os -Wall -DPLATFORM_WEB

              emar rcs libraylib.a rcore.o rshapes.o rtextures.o rtext.o rmodels.o utils.o raudio.o
        '';
        installPhase = ''
          cp libraylib.a $out
        '';
      };
    in
      pkgs.stdenv.mkDerivation {
        name = "chip8-web";
        src = ./.;
        buildPhase = ''
          export PATH=${pkgs.emscripten}/bin:$PATH
          export C_INCLUDE_PATH=${pkgs.raylib}/include
          emcc -c -DPLATFORM_WEB -o main.o src/main.c -s EXPORTED_FUNCTIONS="['_switch_rom']"
          emcc -c -DPLATFORM_WEB -o chip8.o src/chip8.c
          mkdir -p game
          emcc -o game/index.html -0 -s FORCE_FILESYSTEM=1 -s USE_GLFW=3 -s EXPORTED_RUNTIME_METHODS="['cwrap']" --shell-file ./minshell.html --preload-file ./programs --preload-file ./shaders_es ${raylib-web} main.o chip8.o
        '';
        installPhase = ''
          cp -r game $out
        '';
      };
    devShells.${system}.default = pkgs.mkShell {
      packages = with pkgs; [
        nixgl.nixGLIntel
        gcc
        raylib
        emscripten
        valgrind
        llvmPackages.clang-tools
      ];
    };
  };
}
