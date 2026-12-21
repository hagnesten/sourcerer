#pragma once

#include "frame/link/api.h"
#include "frame/studio/studio.h"

namespace frame {

	class bridge : public link::host, public link::painter {

	public:

		explicit bridge ( studio& home ) : owner ( home ) { }

		uint32_t version ( ) const override;

		link::painter& paint ( ) override;

		const link::input& now ( ) const override;

		optics::color ink ( link::tone value ) const override;

		link::widget& state ( uint64_t id ) override;

		bool interact ( uint64_t id, math::rect area, link::widget& item ) override;

		bool over ( math::rect area ) const override;

		void scroll_region ( uint64_t id, math::rect area ) override;

		float take_wheel ( uint64_t id ) override;

		void tip ( uint64_t id, const wchar_t* text, math::rect anchor ) override;

		bool icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text ) override;

		bool button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary ) override;

		bool text_field ( uint64_t id, link::field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, optics::font role ) override;

		void set_field_text ( link::field& value, const wchar_t* text ) override;

		bool focused ( const link::field& value ) const override;

		void focus ( uint64_t id, link::field& value, bool select ) override;

		bool editing ( ) const override;

		bool chip ( uint64_t id, math::rect area, const wchar_t* label, bool picked, bool enabled ) override;

		float chip_width ( const wchar_t* label ) override;

		int32_t list ( const char* name, math::rect area, link::scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled ) override;

		void scrollbar ( uint64_t id, math::rect track, link::scroller& item, float content, float page ) override;

		bool splitter ( uint64_t id, math::rect area, bool vertical ) override;

		void cursor ( link::pointer kind ) override;

		void redraw ( int32_t frames ) override;

		void ask ( link::request kind, const wchar_t* filter ) override;

		void log ( link::note kind, const wchar_t* text ) override;

		void remember_recent ( const wchar_t* path ) override;

		bool binary_loaded ( ) const override;

		void show ( link::tool& owner_tool ) override;

		bool shown ( const link::tool& owner_tool ) const override;

		void* service ( const wchar_t* name ) override;

		const wchar_t* argument ( const wchar_t* name ) const override;

		bool scene_ready ( ) const override;

		bool scene_claim ( const void* who ) override;

		void scene_size ( int32_t width, int32_t height ) override;

		bool scene_mesh ( const float* vertices, int32_t vertex_count, const uint32_t* indices, int32_t index_count ) override;

		bool scene_texture ( int32_t slot, const uint8_t* data, int32_t width, int32_t height, int32_t format ) override;

		void scene_forget_textures ( ) override;

		void scene_parts ( const int32_t* parts, int32_t count ) override;

		bool scene_lines ( const float* vertices, int32_t count ) override;

		bool scene_update_vertices ( const float* vertices, int32_t count ) override;

		bool scene_render ( const float* matrix, const float* light, const float* eye, int32_t width, int32_t height, optics::color background ) override;

		void scene_mode ( link::scene_view mode ) override;

		void scene_material_flags ( int32_t material, int32_t flags ) override;

		void scene_material_illum ( int32_t material, const float* values ) override;

		void scene_shadow_bounds ( const float* center, float radius, bool enabled ) override;

		void scene_stage ( bool floor, const float* center, float half, optics::color tint, bool transparent ) override;

		void scene_holo ( const float* palette ) override;

		void scene_show_mesh ( bool shown_mesh ) override;

		bool particle_texture ( int32_t slot, const uint8_t* data, int32_t width, int32_t height, int32_t format ) override;

		bool particle_upload ( const float* vertices, int32_t count, const int32_t* batches, int32_t batch_count ) override;

		bool picture_upload ( const uint8_t* bgra, int32_t width, int32_t height ) override;

		void picture_forget ( ) override;

		uint32_t picture_stamp ( ) const override;

		bool scene_read ( uint8_t* bgra, int32_t room, int32_t& width, int32_t& height ) override;

		float text ( const wchar_t* value, optics::font role, math::vec2 at, optics::color tint, optics::align placement, float max_width ) override;

		float measure ( const wchar_t* value, optics::font role ) override;

		float paragraph ( const wchar_t* value, optics::font role, math::vec2 at, float width, optics::color tint ) override;

		void fill ( math::rect area, float radius, optics::color tint ) override;

		void outline ( math::rect area, float radius, optics::color inside, float width, optics::color border ) override;

		void icon ( uint32_t code, math::vec2 center, float size, optics::color tint ) override;

		void circle ( math::vec2 center, float radius, optics::color tint ) override;

		void ring ( math::vec2 center, float radius, float width, float start, float sweep, optics::color tint ) override;

		void push_clip ( math::rect area ) override;

		void pop_clip ( ) override;

		void push_alpha ( float alpha ) override;

		void pop ( ) override;

		void scene ( math::rect area, float radius, float alpha ) override;

		void picture ( math::rect area, math::rect uv, bool sharp, float light, float dark ) override;

		studio& owner;
		mutable link::input live;
		const void* scene_owner = nullptr;

	};

}