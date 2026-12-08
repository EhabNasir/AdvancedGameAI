const builtin = @import("builtin");

const std = @import("std");

pub fn addGame(b: *std.Build, name: []const u8, source_paths: []const []const u8) *std.Build.Step.Compile {
    const game = b.addExecutable(.{
        .name = name,

        .root_module = b.createModule(.{
            .target = build_target,
            .optimize = build_optimize,
            .link_libc = true,
            .link_libcpp = true,
        }),
    });

    game.root_module.addIncludePath(b.path("."));

    for (source_paths) |source_path| {
        game.root_module.addCSourceFile(.{
            .file = b.path(b.pathJoin(&.{ name, source_path })),
            .language = .cpp,
            .flags = &[_][]const u8{"-std=c++20"},
        });
    }

    game.root_module.addIncludePath(b.path(sdl_include));
    game.root_module.linkLibrary(sdlgame_lib);

    for (sdl_libs) |lib| {
        game.root_module.linkSystemLibrary(lib, .{
            .needed = true,
        });
    }

    return game;
}

pub fn build(b: *std.Build) void {
    build_target = b.standardTargetOptions(.{});
    build_optimize = b.standardOptimizeOption(.{});

    const sdlgame_sources = &[_][]const u8{
        "SDLGame/app.cpp",
        "SDLGame/colors.cpp",
        "SDLGame/shape.cpp",
        "SDLGame/gui.cpp",
    };

    sdlgame_lib = b.addLibrary(.{
        .name = "SDLGame",

        .root_module = b.createModule(.{
            .target = build_target,
            .optimize = build_optimize,
            .link_libc = true,
            .link_libcpp = true,
        }),
    });

    sdlgame_lib.root_module.addIncludePath(b.path("."));

    for (sdlgame_sources) |src| {
        sdlgame_lib.root_module.addCSourceFile(.{
            .file = b.path(src),
            .language = .cpp,
            .flags = &[_][]const u8{"-std=c++20"},
        });
    }

    sdlgame_lib.root_module.addIncludePath(b.path(sdl_include));
    b.installArtifact(sdlgame_lib);

    b.installArtifact(addGame(b, "Forester", &[_][]const u8{
        "agent.cpp",
        "bandit.cpp",
        "entity.cpp",
        "gfx.cpp",
        "hud.cpp",
        "main.cpp",
        "plan.cpp",
        "world.cpp",
    }));
}

var build_optimize: std.builtin.OptimizeMode = undefined;

var build_target: std.Build.ResolvedTarget = undefined;

const sdl_libs = switch (builtin.target.os.tag) {
    .linux => [_][]const u8{
        "SDL3",
        "SDL3_image",
        "SDL3_ttf",
    },

    else => |os| {
        @compileError(@tagName(os) ++ " is not a supported platform");
    },
};

const sdl_include = "include";

var sdlgame_lib: *std.Build.Step.Compile = undefined;
