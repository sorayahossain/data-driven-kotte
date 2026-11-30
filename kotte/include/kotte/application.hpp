#pragma once

#include "kotte/asset_manager.hpp"
#include "kotte/asset_registry.hpp"
#include "kotte/camera.hpp"
#include "kotte/character_sprite.hpp"
#include "kotte/config.hpp"
#include "kotte/entity.hpp"
#include "kotte/entity_store.hpp"
#include "kotte/input.hpp"
#include "kotte/level.hpp"
#include "kotte/random.hpp"
#include "kotte/renderer.hpp"
#include "kotte/spatial_grid.hpp"
#include "kotte/tile_map.hpp"
#include "kotte/window.hpp"

#include <cstddef>
#include <cstdint>
#include <raylib.h>
#include <string_view>
#include <vector>

namespace kotte
{
    struct CollisionDiagnostics final {
        std::size_t enemy_updates = 0;
        std::size_t movement_attempts = 0;
        std::size_t spatial_queries = 0;
        std::size_t cells_visited = 0;
        std::size_t candidate_references = 0;
        std::size_t unique_candidates = 0;
        std::size_t exact_tests = 0;
        std::size_t contacts = 0;
        std::size_t boundary_blocks = 0;
        std::size_t wall_blocks = 0;
        std::size_t blocked_moves = 0;
        std::size_t enemy_turns = 0;
    };

    class Application final{
    public:
        Application(
            int window_width,
            int window_height,
            std::string_view title,
            const Config& config,
            const Level& level,
            const AssetRegistry& asset_registry,
            int target_fps = 0);

        Application(const Application&) = delete;
        Application& operator=(const Application&) = delete;

        void run();
        void request_exit() noexcept;

    private:
        struct FrameActions final {
            Vector2 player_movement_direction{};
            bool place_bomb = false;
        };

        struct PlaceBombRequest final {
            EntityHandle owner;
            Vector2 world_position{};
        };

        struct BombDetonated final {
            EntityHandle bomb;
            EntityHandle owner;
            Vector2 world_position{};
            std::uint8_t blast_range = 0;
        };

        struct DestroyEntityRequest final {
            EntityHandle entity;
        };

        struct BlastEffect final {
            std::vector<Vector2> tile_centres;
            float remaining_seconds = 0.0f;
        };

        void run_frame(float delta_time);
        void begin_frame() noexcept;
        void collect_frame_actions() noexcept;
        void update_gameplay(float delta_time);
        void update_timed_gameplay(float delta_time);
        void resolve_gameplay_facts();
        void apply_structural_mutations();
        void update_presentation(float delta_time);
        void update_player(float delta_time);
        void try_move_player(Vector2 axis_displacement);
        void update_enemies(float delta_time);
        void queue_bomb_placement();
        void apply_entity_destructions();
        void apply_bomb_placements();
        [[nodiscard]] bool resolve_blast_tile(
            BlastEffect& effect,
            int column,
            int row);
        void append_blast_ray(
            BlastEffect& effect,
            int origin_column,
            int origin_row,
            int column_step,
            int row_step,
            std::uint8_t range);
        void update_camera(float delta_time) noexcept;
        void render();
        void populate_entities(const Level& level);
        void initialize_enemies();
        [[nodiscard]] Entity& entity(EntityHandle handle) noexcept;
        [[nodiscard]] const Entity& entity(EntityHandle handle) const noexcept;
        [[nodiscard]] Entity& player() noexcept;
        [[nodiscard]] const Entity& player() const noexcept;
        [[nodiscard]] Rectangle entity_world_bounds(const Entity& entity) const noexcept;
        [[nodiscard]] Rectangle entity_collision_bounds(const Entity& entity) const noexcept;
        [[nodiscard]] Rectangle walkable_world_bounds() const noexcept;
        [[nodiscard]] bool collision_bounds_overlap_wall(Rectangle collision_bounds) const noexcept;
        [[nodiscard]] bool entity_movement_is_blocked(
            EntityHandle moving_entity_handle,
            Vector2 proposed_position);
        [[nodiscard]] static bool is_solid(EntityKind kind) noexcept;
        [[nodiscard]] static Vector2 cardinal_vector(CardinalDirection direction) noexcept;
        [[nodiscard]] CardinalDirection different_enemy_direction(CardinalDirection current_direction);
        [[nodiscard]] bool owner_has_active_bomb(EntityHandle owner) const noexcept;
        [[nodiscard]] static Vector2 tile_centre(Vector2 world_position) noexcept;
        [[nodiscard]] static Vector2 tile_centre(int column, int row) noexcept;
        [[nodiscard]] static Vector2 tile_floor_anchor(int column, int row) noexcept;
        [[nodiscard]] static Color entity_color(EntityKind kind) noexcept;
        [[nodiscard]] static float entity_roundness(EntityKind kind) noexcept;
        // Matches the native size of the bombman asset pack's floor tiles
        // (tile_env*_floor.png); wall, crate and character art stands taller
        // than a single tile and is anchored at its base, not squeezed to fit.
        static constexpr int tile_width_ = 50;
        static constexpr int tile_height_ = 45;
        static constexpr int spatial_cell_tiles_ = 8;
        static constexpr float spatial_cell_size_ = tile_width_ * spatial_cell_tiles_;
        static constexpr float player_speed_ = 240.0f;
        static constexpr float enemy_speed_ = 80.0f;
        static constexpr float bomb_fuse_seconds_ = 2.0f;
        static constexpr std::uint8_t bomb_blast_range_ = 3;
        static constexpr float blast_effect_seconds_ = 0.35f;
        static constexpr Color background_color_{0x11, 0x22, 0x33, 0xff};
        // Plain-rectangle colors for whatever has no art yet (bombs, blasts);
        // textured kinds keep one too as a debugging aid.
        static constexpr Color player_color_{0xf2, 0xc1, 0x4e, 0xff};
        static constexpr Color bomb_color_{0x20, 0x24, 0x2a, 0xff};
        static constexpr Color blast_color_{0xf2, 0x8f, 0x3b, 0xe8};
        static constexpr Color crate_color_{0xb0, 0x72, 0x3c, 0xff};
        static constexpr Color enemy_color_{0xd9, 0x4f, 0x70, 0xff};
        static constexpr Color wall_color_{0x78, 0x5f, 0x47, 0xff};

        Window window_; // Constructed first, destroyed last.
        // Textures belong to the window's GL context, so the manager that
        // owns them comes right after it. The handles below are non-owning
        // views into the manager, looked up once at construction.
        AssetManager assets_;
        Texture2D floor_texture_;
        Texture2D wall_texture_;
        Texture2D crate_texture_;
        CharacterSprite player_sprite_;
        CharacterSprite enemy_sprite_;
        Input input_;
        Camera camera_;
        Random random_;
        TileMap map_;
        EntityStore entities_;
        std::vector<EntityHandle> enemy_handles_;
        std::vector<EntityHandle> active_bomb_handles_;
        SpatialGrid spatial_grid_;
        Renderer renderer_;
        FrameActions frame_actions_;
        std::vector<PlaceBombRequest> place_bomb_requests_;
        std::vector<BombDetonated> bomb_detonated_facts_;
        std::vector<DestroyEntityRequest> destroy_entity_requests_;
        std::vector<BlastEffect> blast_effects_;
        CollisionDiagnostics collision_diagnostics_;
        Config config_;
        EntityHandle player_handle_;
        bool exit_requested_ = false;
    };
}
