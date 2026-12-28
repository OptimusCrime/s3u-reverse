set(S3RE_SOURCES
    # src/s3re/: DLL main, hooks, logs
    dllmain.cpp
    crash_log.cpp
    debug_log.cpp
    hooks.cpp
    log.cpp
    pristine_code.cpp
    s3re.def

    # host/: s3re.dll inside s3re_host.exe (no S3.EXE code runs;
    # docs/standalone_plan.md): jumps over int 3, start-up and exit, the
    # host's C runtime functions
    host/host_mode.cpp
    host/game_start.cpp
    host/our_data.cpp
    host/game_constants.cpp
    host/game_imports.cpp
    host/registry_view.cpp
    host/direct_play.cpp
    host/direct_play_tests.cpp
    host/network_bytes.h
    host/play_session.cpp
    host/play_session.h
    host/play_transport.h
    host/own_transport.cpp
    host/directplay_transport.cpp
    host/directplay_messages.cpp
    host/directplay_messages.h
    host/components.cpp
    host/components.h
    host/display.cpp
    host/display_screen.h
    host/display_screen_windows.cpp
    host/films/avi_file.cpp
    host/films/avi_file.h
    host/films/film_picture.cpp
    host/films/film_picture.h
    host/films/film_player.cpp
    host/films/film_player.h
    host/films/indeo5.cpp
    host/films/indeo5.h
    host/films/indeo5_tables.h
    host/sound_mixer.cpp
    host/sound_mixer.h
    host/sound_mixer_tests.cpp
    host/sound_output.cpp
    host/game_texts.cpp
    host/game_variables.cpp
    host/data_relocation.cpp
    host/code_targets.cpp
    host/data_pointers.cpp

    # test/: the differential test harness
    test/difftest.cpp
    test/fake_ddraw.cpp
    test/fake_dsound.cpp
    test/fake_gdi.cpp
    test/fake_win32.cpp
    test/harness_selftest.cpp
    test/scene.cpp
    test/raw_call.cpp

    # system/: the game's own declarations of what it takes from the system
    # (docs/windows_free_plan.md)
    system/c_library.cpp
    system/clock.cpp
    system/drawing.cpp
    system/environment_variables.cpp
    system/files.cpp
    system/geometry.cpp
    system/languages.cpp
    system/media.cpp
    system/memory.cpp
    system/program.cpp
    system/registry.cpp
    system/threads.cpp
    system/windowing.cpp

    # msvc6/: MSVC 6.0 library code (std::string, exceptions)
    msvc6/catch_match.cpp
    msvc6/static_string_inits.cpp
    msvc6/static_stubs.cpp
    msvc6/std_xthrow.cpp
    msvc6/static_init_table.cpp
    msvc6/static_stub_atexit.cpp
    msvc6/static_stub_concat.cpp
    msvc6/static_stub_dtors.cpp
    msvc6/static_stub_entries.cpp
    msvc6/static_stub_floats.cpp
    msvc6/static_stub_guards.cpp
    msvc6/static_stub_jumps.cpp
    msvc6/static_stub_strings.cpp
    msvc6/static_stub_others.cpp
    msvc6/deleting_destructors.cpp
    msvc6/import_thunks.cpp
    msvc6/thunks.cpp
    msvc6/thunks_adjustor.cpp
    msvc6/class_data.cpp
    msvc6/virtual_base.cpp
    msvc6/vtable_tables.cpp
    msvc6/vtable_tables_tests.cpp
    msvc6/thunks_vtordisp.cpp
    msvc6/crt_arith.cpp
    msvc6/crt_convert.cpp
    msvc6/crt_eh_vector.cpp
    msvc6/crt_format.cpp
    msvc6/crt_float.cpp
    msvc6/crt_heap.cpp
    msvc6/crt_input.cpp
    msvc6/crt_misc.cpp
    msvc6/crt_output.cpp
    msvc6/crt_random.cpp
    msvc6/crt_rtti.cpp
    msvc6/host_crt_files.cpp
    msvc6/host_crt_heap.cpp
    host/guard_heap.cpp
    msvc6/host_crt_locale.cpp
    msvc6/host_crt_misc.cpp
    msvc6/host_crt_stdio.cpp
    msvc6/host_crt_threads.cpp
    msvc6/host_crt_time.cpp
    msvc6/system_c.cpp
    msvc6/system_c.h
    msvc6/crt_setjmp.cpp
    msvc6/crt_strings.cpp
    msvc6/crt_support.cpp
    msvc6/crt_time.cpp
    msvc6/eh_vector_elements.cpp
    msvc6/exception_classes.cpp
    msvc6/exceptions.cpp
    msvc6/host_crt_iostream.cpp
    msvc6/host_crt_iostream_tests.cpp
    msvc6/host_crt_iostream_parts_tests.cpp
    msvc6/host_crt_streambuf.cpp
    msvc6/host_crt_eh.cpp
    msvc6/host_crt_eh_safeseh.asm
    msvc6/host_crt_eh_tests.cpp
    msvc6/host_crt_eh_tests_safeseh.asm
    msvc6/host_crt_float.cpp
    msvc6/old_iostream.cpp
    msvc6/string.cpp
    msvc6/stl_helpers.cpp
    msvc6/string_search.cpp
    msvc6/wstring.cpp
    msvc6/wstring_assign_chars.cpp

    # watcom/: Watcom container library code
    watcom/vectors_lobby.cpp
    watcom/vectors_protocol.cpp
    watcom/vectors_sessions.cpp
    watcom/vectors_net_thread.cpp
    watcom/vectors_framework.cpp
    watcom/vectors_ui.cpp
    watcom/vectors_settings.cpp
    watcom/vectors_values.cpp
    watcom/slist_destructors.cpp
    watcom/isv_slist.cpp
    watcom/lobby_containers.cpp
    watcom/lobby_record_vectors.cpp
    watcom/lobby_vector_members.cpp
    watcom/lobby_image_vectors.cpp
    watcom/list_deleters.cpp
    watcom/list_iterators.cpp
    watcom/skiplist_base.cpp
    watcom/skiplist_dicts.cpp
    watcom/skiplist_nodes.cpp
    watcom/skiplist_nodes2.cpp
    watcom/skiplist_ops.cpp
    watcom/sorted_find.cpp
    watcom/ptr_vector.cpp
    watcom/string_vector.cpp
    watcom/ushort_vector.cpp
    watcom/vector_callbacks.cpp
    watcom/vector_index.cpp
    watcom/vector_elements.cpp
    watcom/vector_init.cpp
    watcom/vector_insert.cpp
    watcom/vector_copies.cpp
    watcom/protocol_vectors.cpp
    watcom/server_data_vector.cpp
    watcom/record8_vector.cpp
    watcom/running_session_vector.cpp
    watcom/lobby_pair_vectors.cpp

    # thirdparty/: libpng 1.0.2, zlib 1.1.3 and PaintLib (the PNG decoder)
    thirdparty/paintlib.cpp
    thirdparty/png_core.cpp
    thirdparty/png_create_read.cpp
    thirdparty/png_error.cpp
    thirdparty/png_mem.cpp
    thirdparty/png_read_destroy.cpp
    thirdparty/png_rtran_rows.cpp
    thirdparty/png_rutil_chunks.cpp
    thirdparty/png_rutil_chunks2.cpp
    thirdparty/png_read.cpp
    thirdparty/png_read_tests.cpp
    thirdparty/exception_handler.cpp
    thirdparty/exception_report.cpp
    thirdparty/paintlib2.cpp
    thirdparty/paintlib_decode.cpp
    thirdparty/paintlib_errors.cpp
    thirdparty/paintlib_make_bmp.cpp
    thirdparty/png_rtran.cpp
    thirdparty/png_gamma.cpp
    thirdparty/png_background.cpp
    thirdparty/png_rutil_rows.cpp
    thirdparty/png_set.cpp
    thirdparty/zlib_checksums.cpp
    thirdparty/zlib_inflate.cpp
    thirdparty/zlib_inflate_setup.cpp
    thirdparty/zlib_inflate_tests.cpp

    # tooling/: launcher features: --fast, --random-map, --load-save, --lobby-*, --exit-after-seconds, --windowed
    tooling/exit_timer.cpp
    tooling/fast.cpp
    tooling/fault_inject.cpp
    tooling/fault_inject.h
    tooling/ftp_redirect.cpp
    tooling/ftp_redirect.h
    tooling/lan_start.cpp
    tooling/lobby_start.cpp
    tooling/lobby_script.cpp
    tooling/lobby_script.h
    tooling/menu_script.cpp
    tooling/dialog_class.h
    tooling/menu_script.h
    tooling/net_schedule.cpp
    tooling/give_up.cpp
    tooling/give_up.h
    tooling/input_inject.cpp
    tooling/input_points.cpp
    tooling/input_codes.h
    tooling/input_inject.h
    tooling/input_script.cpp
    tooling/input_script.h
    tooling/save_at.cpp
    tooling/save_at.h
    tooling/showroom.cpp
    tooling/showroom.h
    tooling/shutdown.cpp
    tooling/simulate.cpp
    tooling/simulate.h
    tooling/spell_test.cpp
    tooling/spell_test.h
    tooling/desync_test.cpp
    tooling/desync_test.h
    tooling/test_commands.cpp
    tooling/test_commands.h
    tooling/trade_test.cpp
    tooling/trade_test.h
    tooling/workshop_test.cpp
    tooling/workshop_test.h
    tooling/tutorial_walk.cpp
    tooling/tutorial_walk.h
    tooling/random_map_start.cpp
    tooling/registry_guard.cpp
    tooling/registry_guard.h
    tooling/savegame_start.cpp
    tooling/screen_hash.cpp
    tooling/screen_hash.h
    tooling/windowed.cpp

    # tooling/trace/: the determinism trace
    tooling/trace/determinism.cpp

    # tooling/replay/: command recorder and replay
    tooling/replay/command_log.cpp

    # game/world/: CGameData basics: RNG, players, statistics, counters, tables
    game/world/game_data_ctor.cpp
    game/world/counting.cpp
    game/world/finish_initialising.cpp
    game/world/id_allocators.cpp
    game/world/notifications.cpp
    game/world/player_presence.cpp
    game/world/player_queries.cpp
    game/world/player_info.cpp
    game/world/player_info_tests.cpp
    game/world/players.cpp
    game/world/random.cpp
    game/world/statistics.cpp
    game/world/world_search.cpp
    game/world/init_after_map_load.cpp
    game/world/offset_table.cpp
    game/world/world_object.cpp
    game/world/world_tables.cpp

    # game/map/: tiles, directions, areas and regions, territory, fog of war, minimap
    game/map/area_split.cpp
    game/map/flood_fills.cpp
    game/map/fog_of_war.cpp
    game/map/load_map.cpp
    game/map/load_map_tests.cpp
    game/map/map.cpp
    game/map/map_areas.cpp
    game/map/map_directions.cpp
    game/map/map_marks.cpp
    game/map/map_neighbourhood.cpp
    game/map/map_regions.cpp
    game/map/map_terrain.cpp
    game/map/minimap.cpp
    game/map/player_towns.cpp
    game/map/player_towns_tests.cpp
    game/map/terrain_updates.cpp
    game/map/territory.cpp

    # game/mapgen/: the random map generator
    game/mapgen/map_generation.cpp
    game/mapgen/world_create.cpp

    # game/environment/: UpdateEnvironment and the map effects
    game/environment/environment.cpp
    game/environment/map_effect_expiry.cpp
    game/environment/map_effect_queries.cpp
    game/environment/map_effect_spawns.cpp
    game/environment/map_effects.cpp

    # game/economy/: UpdateEconomy, goods piles and their moves
    game/economy/area_piles.cpp
    game/economy/economy.cpp
    game/economy/economy_helpers.cpp
    game/economy/goods_piles.cpp
    game/economy/pile_goods_moves.cpp
    game/economy/update_economy.cpp

    # game/buildings/: building sites, construction, crushing, flags, goods
    game/buildings/building_crush.cpp
    game/buildings/building_done.cpp
    game/buildings/building_flags.cpp
    game/buildings/building_goods.cpp
    game/buildings/building_sites.cpp
    game/buildings/building_tiles.cpp

    # game/settlers/: UpdateSettlers, settler records, walking, soldiers
    game/settlers/miner_jobs.cpp
    game/settlers/settler_idle.cpp
    game/settlers/settler_queries.cpp
    game/settlers/settler_records.cpp
    game/settlers/settler_spawn.cpp
    game/settlers/settler_walk.cpp
    game/settlers/settlers.cpp
    game/settlers/soldier.cpp
    game/settlers/update_settlers.cpp

    # game/settlers/jobs/: the job handlers of UpdateSettlers
    game/settlers/jobs/settler_jobs_building.cpp
    game/settlers/jobs/settler_jobs_drinks.cpp
    game/settlers/jobs/settler_jobs_food.cpp
    game/settlers/jobs/settler_jobs_metal.cpp
    game/settlers/jobs/settler_jobs_special.cpp
    game/settlers/jobs/settler_jobs_units.cpp

    # game/pathing/: the pathfinder (Dirk/Pathing.cpp)
    game/pathing/pathing.cpp
    game/pathing/reciprocals.cpp

    # game/spells/: the god events (Volker/GodlyEvents.cpp)
    game/spells/godly_events.cpp
    game/spells/spell_effects.cpp
    game/spells/spell_goods.cpp
    game/spells/spell_units.cpp
    game/spells/spells.cpp
    game/spells/spells_land.cpp

    # game/logic/: CLogicThread: Step, game end, victory conditions, UI state in the world
    game/logic/finish_game.cpp
    game/logic/logic_lobby.cpp
    game/logic/game_end.cpp
    game/logic/game_end_check.cpp
    game/logic/load_save_game.cpp
    game/logic/load_save_game_tests.cpp
    game/logic/save_game.cpp
    game/logic/save_game_tests.cpp
    game/logic/save_game_to_slot.cpp
    game/logic/draw_data.cpp
    game/logic/draw_data_publish.cpp
    game/logic/logic_helpers.cpp
    game/logic/logic_music.cpp
    game/logic/logic_thread.cpp
    game/logic/logic_thread_dtor.cpp
    game/logic/message_lines.cpp
    game/logic/logic_thread_members.cpp
    game/logic/objectives.cpp
    game/logic/ui_overlays.cpp
    game/logic/ui_state.cpp
    game/logic/victory_conditions.cpp
    game/logic/message_queue.cpp
    game/logic/event_queue_overflow.cpp
    game/logic/message_queue_lifetime.cpp
    game/logic/logic_step.cpp
    game/logic/tutorial.cpp
    game/logic/logic_thread_calls.cpp
    game/logic/multiplayer_save.cpp
    game/logic/logic_thread_ctor.cpp
    game/logic/save_slot_info.cpp
    game/logic/logic_on_start.cpp
    game/logic/logic_on_start_tests.cpp
    game/logic/sync_dump.cpp
    game/logic/prepare_draw_data.cpp
    game/logic/prepare_draw_data_tests.cpp

    # game/logic/commands/: ExecuteCommands and its parts
    game/logic/commands/command_helpers.cpp
    game/logic/commands/execute_commands.cpp
    game/logic/commands/execute_commands_areas.cpp
    game/logic/commands/execute_commands_net.cpp
    game/logic/commands/execute_commands_trade.cpp
    game/logic/commands/execute_commands_units.cpp

    # game/logic/events/: ProcessEvents and its parts
    game/logic/events/events_build_menu.cpp
    game/logic/events/events_building_info.cpp
    game/logic/events/events_keys.cpp
    game/logic/events/events_map.cpp
    game/logic/events/events_message_menus.cpp
    game/logic/events/events_mouse.cpp
    game/logic/events/events_panel.cpp
    game/logic/events/events_players.cpp
    game/logic/events/events_settler_menus.cpp
    game/logic/events/events_soldiers.cpp
    game/logic/events/events_statistics.cpp
    game/logic/events/process_events.cpp
    game/logic/events/process_events_tests.cpp

    # game/ai/: computer players (Rainer/*.cpp)
    game/ai/ai_agent_factory.cpp
    game/ai/ai_agent_slots.cpp
    game/ai/ai_constant_slots.cpp
    game/ai/ai_agents.cpp
    game/ai/ai_area_events.cpp
    game/ai/ai_has_basic_economy.cpp
    game/ai/ai_area_records.cpp
    game/ai/ai_area_site_lists.cpp
    game/ai/ai_army.cpp
    game/ai/ai_army_attack.cpp
    game/ai/ai_army_groups.cpp
    game/ai/ai_army_orders.cpp
    game/ai/ai_battle_spells.cpp
    game/ai/ai_building_finished.cpp
    game/ai/ai_building_orders.cpp
    game/ai/ai_building_queries.cpp
    game/ai/ai_cell_resources.cpp
    game/ai/ai_census.cpp
    game/ai/ai_centrum_check.cpp
    game/ai/ai_census_settlers.cpp
    game/ai/ai_commands.cpp
    game/ai/ai_computer_player.cpp
    game/ai/ai_computer_player_init.cpp
    game/ai/ai_computer_player_step.cpp
    game/ai/ai_economy_actions.cpp
    game/ai/ai_economy_conditions.cpp
    game/ai/ai_economy_consider.cpp
    game/ai/ai_economy_run.cpp
    game/ai/ai_economy_snapshot.cpp
    game/ai/ai_enemy_search.cpp
    game/ai/ai_evaland.cpp
    game/ai/ai_expand_empire_agent.cpp
    game/ai/ai_evaland_cells.cpp
    game/ai/ai_force_production.cpp
    game/ai/ai_ground_request.cpp
    game/ai/ai_helpers.cpp
    game/ai/ai_land_queries.cpp
    game/ai/ai_map_queries.cpp
    game/ai/ai_map_worker_agent.cpp
    game/ai/ai_military.cpp
    game/ai/ai_player_nodes.cpp
    game/ai/ai_prioritize_site.cpp
    game/ai/ai_request_agents.cpp
    game/ai/ai_request_execute.cpp
    game/ai/ai_request_notes.cpp
    game/ai/ai_safety_agent.cpp
    game/ai/ai_site_tree.cpp
    game/ai/ai_site_notes.cpp
    game/ai/ai_site_queries.cpp
    game/ai/ai_small_helpers.cpp
    game/ai/ai_soldier_shares.cpp
    game/ai/ai_state.cpp
    game/ai/ai_work_areas.cpp
    game/ai/ai_work_area_finders.cpp
    game/ai/ai_world_events.cpp
    game/ai/ai_wrapped_pos.cpp
    game/ai/ai_field_map.cpp

    # game/fileformats/: the map and savegame container (Dirk::CMapFile)
    game/fileformats/map_file.cpp
    game/fileformats/map_file_io.cpp
    game/fileformats/map_file_io_tests.cpp
    game/fileformats/map_file_stream.cpp
    game/fileformats/map_file_stream_tests.cpp
    game/fileformats/map_file_tests.cpp
    game/fileformats/map_party_setup.cpp

    # game/ui/: CScreenElement and the controls, menu and settings layouts
    game/ui/animated_button.cpp
    game/ui/button.cpp
    game/ui/control.cpp
    game/ui/controls_tests.cpp
    game/ui/group_control.cpp
    game/ui/image_button.cpp
    game/ui/screen.cpp
    game/ui/screen_group.cpp
    game/ui/text_button.cpp
    game/ui/ui_constant_slots.cpp
    game/ui/credits_debug.cpp
    game/ui/credits_fonts.cpp
    game/ui/credits_fonts_tests.cpp
    game/ui/credits_layout.cpp
    game/ui/credits_layout_tests.cpp
    game/ui/credits_view.cpp
    game/ui/credits_view_tests.cpp
    game/ui/game_settings.cpp
    game/ui/game_settings_players.cpp
    game/ui/game_settings_players_tests.cpp
    game/ui/game_settings_load.cpp
    game/ui/game_settings_load_tests.cpp
    game/ui/game_settings_net.cpp
    game/ui/menu_dialog_destructors.cpp
    game/ui/menu_dialog_destructors_large.cpp
    game/ui/load_game_dialog_members.cpp
    game/ui/load_game_campaign_list.cpp
    game/ui/load_game_save_list.cpp
    game/ui/game_launch_start_game.cpp
    game/ui/game_launch_can_start.cpp
    game/ui/game_setup_validate.cpp
    game/ui/map_preview_draw.cpp
    game/ui/list_view_functor.cpp
    game/ui/menu_draw_thread_lifetime.cpp
    game/ui/menu_dialog_members.cpp
    game/ui/menu_thread_members.cpp
    game/ui/menu_thread_screens.cpp
    game/ui/game_settings_new_game.cpp
    game/ui/game_settings_local_player.cpp
    game/ui/game_settings_vectors.cpp
    game/ui/game_settings_access.cpp
    game/ui/game_settings_lifetime.cpp
    game/ui/game_settings_ids.cpp
    game/ui/game_settings_counts.cpp
    game/ui/game_settings_request_stamp.cpp
    game/ui/game_settings_player_update.cpp
    game/ui/game_settings_team_requests.cpp
    game/ui/game_settings_remote_setup.cpp
    game/ui/lobby_dialog_destroy.cpp
    game/ui/lobby_dialog_construct.cpp
    game/ui/game_teams.cpp
    game/ui/screen_element.cpp
    game/ui/ui_button_scroll.cpp
    game/ui/ui_control_destructors.cpp
    game/ui/ui_control_members.cpp
    game/ui/ui_gdi_members.cpp
    game/ui/ui_group_members.cpp
    game/ui/ui_static_text.cpp
    game/ui/ui_text_getters.cpp
    game/ui/ui_updown.cpp
    game/ui/ui_dialog_setters.cpp
    game/ui/lobby_manager_members.cpp
    game/ui/lobby_manager_status.cpp
    game/ui/lobby_manager_enter_state.cpp
    game/ui/lobby_manager_start_game.cpp
    game/ui/lobby_manager_set_option.cpp
    game/ui/lobby_manager_update.cpp
    game/ui/lobby_dialog_banner.cpp
    game/ui/lobby_dialog_private_chats.cpp
    game/ui/lobby_dialog_on_idle.cpp
    game/ui/lobby_dialog_status.cpp
    game/ui/lobby_dialog_join_game.cpp
    game/ui/lobby_dialog_send_chat.cpp
    game/ui/lobby_dialog_invite_chat.cpp
    game/ui/lobby_dialog_chat_selection.cpp
    game/ui/lobby_dialog_chat_selected.cpp
    game/ui/lobby_dialog_list_cells.cpp
    game/ui/lobby_dialog_move_selection.cpp
    game/ui/lobby_dialog_chat_invite.cpp
    game/ui/lobby_dialog_chat_player_cell.cpp
    game/ui/lobby_dialog_chat_send.cpp
    game/ui/lobby_dialog_server_info.cpp
    game/ui/lobby_dialog_game_list.cpp
    game/ui/lobby_dialog_refresh.cpp
    game/ui/lobby_dialog_chat_command.cpp
    game/ui/lobby_dialog_destructors.cpp
    game/ui/lobby_dialog_members.cpp
    game/ui/ui_list_selection.cpp
    game/ui/ui_screen_queue.cpp
    game/ui/ui_list_view_cells.cpp
    game/ui/ui_text_view_layout.cpp
    game/ui/ui_control_input.cpp
    game/ui/ui_dropdown_text.cpp
    game/ui/ui_list_vectors.cpp
    game/ui/ui_group_children.cpp
    game/ui/ui_image_draws.cpp
    game/ui/ui_list_parts.cpp
    game/ui/ui_dialog_globals.cpp
    game/ui/ui_list_view_setters.cpp
    game/ui/ui_list_view_lines.cpp
    game/ui/ui_list_view_columns.cpp
    game/ui/ui_list_view_cell_create.cpp
    game/ui/ui_control_constructors.cpp
    game/ui/ui_text_draws.cpp
    game/ui/ui_dialog_fonts.cpp
    game/ui/ui_text_reflow.cpp
    game/ui/ui_edit_text.cpp
    game/ui/ui_text_draws_tests.cpp
    game/ui/ui_text_control_constructors.cpp
    game/ui/ui_text_control_constructors_tests.cpp
    game/ui/ui_surface_draws.cpp
    game/ui/ui_dialog_init.cpp
    game/ui/ui_scroll_callbacks.cpp
    game/ui/ui_text_button_text.cpp
    game/ui/ui_edit_setters.cpp
    game/ui/ui_dialog_focus.cpp
    game/ui/ui_list_items.cpp
    game/ui/ui_text_view_text.cpp
    game/ui/ui_list_destructors.cpp
    game/ui/game_team_slots.cpp
    game/ui/game_launch_on_idle.cpp
    game/ui/game_launch_player_list.cpp
    game/ui/game_launch_player_row.cpp
    game/ui/briefing_audio.cpp
    game/ui/string_dict_iter_value.cpp
    game/ui/message_box_ok.cpp
    game/ui/main_menu_credits.cpp
    game/ui/lobby_message_functor.cpp
    game/ui/drawer_stop_video.cpp
    game/ui/menu_drawer_cursor.cpp
    game/ui/menu_drawer_surfaces.cpp
    game/ui/menu_drawer_video.cpp
    game/ui/menu_thread_start.cpp
    game/ui/menu_thread_update.cpp
    game/ui/map_select_result.cpp
    game/ui/main_menu_campaign_buttons.cpp
    game/ui/main_menu_network_buttons.cpp
    game/ui/main_menu_help.cpp
    game/ui/main_menu_option_button.cpp
    game/ui/main_menu_serial.cpp
    game/ui/main_menu_single_player.cpp
    game/ui/main_menu_tutorial.cpp
    game/ui/campaign_start_mission.cpp
    game/ui/connection_provider_selected.cpp
    game/ui/connection_join_game.cpp
    game/ui/main_menu_construct.cpp
    game/ui/create_group_confirm.cpp
    game/ui/lobby_serial_prompt.cpp
    game/ui/game_settings_slot_info.cpp
    game/ui/download_dialog_poll.cpp
    game/ui/game_player_setup_net_data.cpp
    game/ui/lobby_manager_start.cpp
    game/ui/lobby_manager_game_update.cpp
    game/ui/lobby_dialog_message_box.cpp
    game/ui/lobby_dialog_join_group.cpp
    game/ui/lobby_dialog_create_group.cpp
    game/ui/lobby_dialog_zone_button.cpp
    game/ui/lobby_dialog_private_chat.cpp
    game/ui/lobby_dialog_set_zone.cpp
    game/ui/lobby_dialog_option_box.cpp
    game/ui/briefing_dialog_construct.cpp
    game/ui/load_game_dialog_construct.cpp
    game/ui/load_game_dialog_entry.cpp
    game/ui/game_stats_dialog_construct.cpp
    game/ui/campaign_dialog_construct.cpp
    game/ui/game_launch_dialog_construct.cpp
    game/ui/game_setup_dialog_construct.cpp
    game/ui/prompt_for_cd.cpp
    game/ui/draw_thread_game_ended.cpp
    game/ui/game_launch_slot_cells.cpp
    game/ui/game_launch_chat_cell.cpp
    game/ui/map_select_type_tabs.cpp
    game/ui/map_select_tab_button.cpp
    game/ui/map_select_map_selected.cpp
    game/ui/game_setup_team_setup.cpp
    game/ui/connection_game_selected.cpp
    game/ui/connection_idle.cpp
    game/ui/connection_search_new_game.cpp
    game/ui/game_setup_apply_teams.cpp
    game/ui/game_setup_ok.cpp
    game/ui/game_setup_read_controls.cpp
    game/ui/game_setup_choose_map.cpp
    game/ui/game_setup_team_count.cpp
    game/ui/game_setup_players_per_team.cpp
    game/ui/game_setup_type_button.cpp
    game/ui/map_select_fill_list.cpp
    game/ui/map_select_open.cpp
    game/ui/map_select_dialog_construct.cpp
    game/ui/game_setup_update_controls.cpp
    game/ui/connection_dialog_construct.cpp
    game/ui/nation_select_dialog_construct.cpp
    game/ui/campaign_end_dialog.cpp
    game/ui/lobby_manager_constructor.cpp
    game/ui/lobby_dialog_columns.cpp
    game/ui/lobby_create_player_dialog.cpp
    game/ui/lobby_logon_status_dialog.cpp
    game/ui/lobby_logon_dialog.cpp
    game/ui/lobby_logon_poll.cpp
    game/ui/lobby_download_dialog.cpp
    game/ui/lobby_create_group_dialog.cpp
    game/ui/lobby_logon_status_poll.cpp
    game/ui/map_checksum_check.cpp
    game/ui/lobby_manager_create_game.cpp
    game/ui/credits_dialog.cpp
    game/ui/message_box_dialog.cpp
    game/ui/game_launch_lobby_check.cpp
    game/ui/game_setup_type_options.cpp
    game/ui/map_select_set_current.cpp

    # game/graphics/: graphics data, landscape colours, DirectDraw surface
    game/graphics/draw_thread_start.cpp
    game/graphics/building_slots.cpp
    game/graphics/draw_thread.cpp
    game/graphics/drawer_display_mode.cpp
    game/graphics/drawer_lifetime.cpp
    game/graphics/draw_thread_steps.cpp
    game/graphics/drawer_surfaces.cpp
    game/graphics/directx_surface.cpp
    game/graphics/drawer_buildings.cpp
    game/graphics/drawer_settlers.cpp
    game/graphics/drawer_landscape.cpp
    game/graphics/drawer_objects.cpp
    game/graphics/drawer_queues.cpp
    game/graphics/gfx_draw.cpp
    game/graphics/gfx_files.cpp
    game/graphics/gfx_images.cpp
    game/graphics/gfx_loader.cpp
    game/graphics/gfx_loader_tests.cpp
    game/graphics/gfx_rle.cpp
    game/graphics/gfx_spans.cpp
    game/graphics/graphics_helpers.cpp
    game/graphics/panel_build_menu.cpp
    game/graphics/panel_building_info.cpp
    game/graphics/panel_drawer.cpp
    game/graphics/panel_drawer_tests.cpp
    game/graphics/panel_settlers.cpp
    game/graphics/panel_soldiers.cpp
    game/graphics/panel_statistics.cpp
    game/graphics/text_panels.cpp
    game/graphics/text_panels_tests.cpp
    game/graphics/text_surface.cpp
    game/graphics/text_surface_tests.cpp
    game/graphics/value_bar.cpp
    game/graphics/landscape_blit.cpp
    game/graphics/landscape_blit_tests.cpp
    game/graphics/landscape_colours.cpp
    game/graphics/mouse_surface.cpp
    game/graphics/screen_layout.cpp
    game/graphics/landscape_surface.cpp
    game/graphics/landscape_render.cpp
    game/graphics/landscape_tests.cpp
    game/graphics/drawer_flip.cpp
    game/graphics/drawer_init_surfaces.cpp
    game/graphics/drawer_peer_messages.cpp
    game/graphics/drawer_surface_setup.cpp
    game/graphics/drawer_surface_setup_tests.cpp
    game/graphics/frame_drawer.cpp
    game/graphics/frame_drawer_tests.cpp

    # game/net/: CNetThread, lobby protocol buffer and messages, lobby server records, the lobby helper thread, CMenuSharedData, CNetThreadBase, the lobby client
    game/net/lobby_client.cpp
    game/net/lobby_client_objects.cpp
    game/net/lobby_client_records.cpp
    game/net/lobby_helper_thread.cpp
    game/net/lobby_helper_thread_lifetime.cpp
    game/net/lobby_memory_block.cpp
    game/net/lobby_message_fields.cpp
    game/net/lobby_socket_error.cpp
    game/net/lobby_address_compare.cpp
    game/net/lobby_udp_session.cpp
    game/net/lobby_udp_senders.cpp
    game/net/lobby_message_readers.cpp
    game/net/lobby_message_handler.cpp
    game/net/lobby_messages.cpp
    game/net/lobby_reference_bytes.cpp
    game/net/lobby_game_description.cpp
    game/net/lobby_group.cpp
    game/net/lobby_chat_message.cpp
    game/net/lobby_player_records.cpp
    game/net/lobby_private_chat.cpp
    game/net/lobby_server.cpp
    game/net/lobby_session.cpp
    game/net/lobby_session_chats.cpp
    game/net/lobby_session_lifetime.cpp
    game/net/lobby_session_send.cpp
    game/net/lobby_session_slots.cpp
    game/net/lobby_socket_address.cpp
    game/net/lobby_winsock.cpp
    game/net/menu_shared_construct.cpp
    game/net/menu_shared_data.cpp
    game/net/menu_shared_destroy.cpp
    game/net/menu_net_thread.cpp
    game/net/net_session_small.cpp
    game/net/net_thread.cpp
    game/net/net_thread_base.cpp
    game/net/net_small.cpp
    game/net/net_thread_play_events.cpp
    game/net/net_thread_step.cpp
    game/net/lobby_handler_constant_slots.cpp
    game/net/net_player_setup.cpp
    game/net/event_file_open.cpp
    game/net/net_thread_on_start.cpp
    game/net/net_player_setup_chat.cpp
    game/net/net_bounce_thread.cpp
    game/net/net_thread_timing.cpp
    game/net/net_session_open.cpp
    game/net/net_session_connections.cpp
    game/net/net_thread_timeouts.cpp
    game/net/net_thread_correct_execute.cpp
    game/net/net_thread_left_players.cpp
    game/net/net_session_add_player.cpp
    game/net/net_session_receive_setup.cpp
    game/net/ftp_thread_construct.cpp
    game/net/ftp_thread_main.cpp
    game/net/menu_net_thread_create.cpp
    game/net/menu_net_thread_open.cpp
    game/net/menu_net_thread_sessions.cpp
    game/net/net_session_lifetime.cpp
    game/net/net_session_setups.cpp
    game/net/net_session_players.cpp
    game/net/net_session_local_player.cpp
    game/net/net_thread_construct.cpp
    game/net/net_thread_destroy.cpp
    game/net/menu_net_thread_requests.cpp
    game/net/menu_shared_create_tcp.cpp
    game/net/menu_shared_lobby_connect.cpp
    game/net/menu_shared_requests.cpp
    game/net/net_thread_send_mask.cpp
    game/net/net_thread_tick_message.cpp
    game/net/net_thread_command_message.cpp
    game/net/net_thread_overdue.cpp
    game/net/net_thread_send_steps.cpp
    game/net/net_thread_bundle_server.cpp
    game/net/net_thread_bundle_client.cpp
    game/net/menu_net_thread_enter.cpp
    game/net/menu_net_thread_leave.cpp
    game/net/lobby_chat_vector_insert.cpp
    game/net/net_help_types.cpp
    game/net/protocol_lists.cpp
    game/net/protocol_messages.cpp
    game/net/protocol_players.cpp
    game/net/protocol_index.cpp
    game/net/protocol_player_state.cpp
    game/net/menu_net_thread_lists.cpp
    game/net/menu_net_thread_step.cpp
    game/net/protocol_lifetime.cpp
    game/net/lobby_session_vectors.cpp
    game/net/lobby_session_logout.cpp
    game/net/lobby_group_address.cpp
    game/net/lobby_address_parse.cpp
    game/net/lobby_address_text.cpp
    game/net/lobby_client_construct.cpp
    game/net/lobby_client_destroy.cpp
    game/net/lobby_client_texts.cpp
    game/net/net_session_send_keys.cpp
    game/net/net_thread_min_step.cpp
    game/net/net_session_sync_players.cpp
    game/net/net_session_send_alive.cpp
    game/net/net_thread_broadcast_execute.cpp
    game/net/net_session_become_host.cpp
    game/net/net_thread_acknowledge.cpp
    game/net/net_thread_announce.cpp
    game/net/net_thread_execute_to.cpp
    game/net/net_thread_ping.cpp
    game/net/net_thread_request.cpp
    game/net/lobby_text_reply.cpp
    game/net/lobby_message18_lists.cpp
    game/net/lobby_get_servers.cpp
    game/net/lobby_group_players.cpp
    game/net/lobby_remove_player.cpp
    game/net/lobby_chat_received.cpp
    game/net/lobby_add_group.cpp
    game/net/lobby_result.cpp
    game/net/lobby_own_player.cpp
    game/net/lobby_logon_to_server.cpp
    game/net/lobby_create_group.cpp
    game/net/lobby_open_private_chat.cpp
    game/net/lobby_session_construct.cpp
    game/net/lobby_get_lobby_server.cpp
    game/net/lobby_send_chat.cpp
    game/net/lobby_ignore_player.cpp
    game/net/lobby_chat_log.cpp
    game/net/lobby_patch_infos.cpp
    game/net/lobby_chat_command.cpp
    game/net/protocol_player_update.cpp

    # game/sound/: the sound data (CSoundData, the SND files)
    game/sound/sound_data.cpp
    game/sound/sound_data_tests.cpp
    game/sound/sound_effects.cpp
    game/sound/sound_effects_tests.cpp
    # game/framework/: WinMain, Win32/DirectX framework classes, exceptions, strings
    game/framework/win32_locks.cpp
    game/framework/directx_draw.cpp
    game/framework/directx_draw_tests.cpp
    game/framework/directx_draw_thread.cpp
    game/framework/directx_drawer.cpp
    game/framework/directx_drawer_lifetime.cpp
    game/framework/directx_drawer_destroy.cpp
    game/framework/directx_drawer_tests.cpp
    game/framework/directx_devices.cpp
    game/framework/directx_devices_tests.cpp
    game/framework/directx_gamebase.cpp
    game/framework/directx_gamebase_tests.cpp
    game/framework/directx_com_start.cpp
    game/framework/directx_surface_copy.cpp
    game/framework/directx_surface_copy_tests.cpp
    game/framework/directx_input.cpp
    game/framework/directx_input_tests.cpp
    game/framework/directx_play.cpp
    game/framework/directx_play_players.cpp
    game/framework/directx_play_tests.cpp
    game/framework/directx_netsession.cpp
    game/framework/directx_netsession_game.cpp
    game/framework/directx_sound.cpp
    game/framework/directx_sound_tests.cpp
    game/framework/directx_sound_effect.cpp
    game/framework/directx_sound_effect_tests.cpp
    game/framework/directx_sound_files.cpp
    game/framework/directx_sound_files_tests.cpp
    game/framework/folded_getters.cpp
    game/framework/forwarding_thunks.cpp
    game/framework/framework_constant_slots.cpp
    game/framework/framework_helpers.cpp
    game/framework/framework_small.cpp
    game/framework/game_config.cpp
    game/framework/game_config_fields.cpp
    game/framework/game_config_lobby.cpp
    game/framework/game_config_serial.cpp
    game/framework/game_config_registry.cpp
    game/framework/game_config_registry_tests.cpp
    game/framework/game_config_members.cpp
    game/framework/console_thread_construct.cpp
    game/framework/console_thread_small.cpp
    game/framework/console_thread_members.cpp
    game/framework/main_window.cpp
    game/framework/win32_timer_queue.cpp
    game/framework/win32_timer_proc.cpp
    game/framework/win32_waitable_bag.cpp
    game/framework/win32_waitable_bag_tests.cpp
    game/framework/win32_waitable_wait.cpp
    game/framework/win32_internet.cpp
    game/framework/win32_wininet_loader.cpp
    game/framework/game_config_directx.cpp
    game/framework/misc_helpers.cpp
    game/framework/string_members.cpp
    game/framework/wait_times.cpp
    game/framework/win32_thread_destructors.cpp
    game/framework/win32_app_members.cpp
    game/framework/wide_strings.cpp
    game/framework/win32_cdaudio.cpp
    game/framework/win32_classes.cpp
    game/framework/win32_detach.cpp
    game/framework/win32_errors.cpp
    game/framework/win32_exceptions.cpp
    game/framework/win32_mapping.cpp
    game/framework/win32_mapping_tests.cpp
    game/framework/win32_synchronize.cpp
    game/framework/win32_synchronize_tests.cpp
    game/framework/win32_registry.cpp
    game/framework/win32_registry_tests.cpp
    game/framework/win32_throwers.cpp
    game/framework/win32_throwers_tests.cpp
    game/framework/win32_exception_catch_tests.cpp
    game/framework/win32_structured_exception.cpp
    game/framework/win32_unhandled.cpp
    game/framework/win32_unhandled_tests.cpp
    game/framework/win32_thread_execute.cpp
    game/framework/win32_thread_execute_safeseh.asm
    game/framework/win32_thread_execute_tests.cpp
    game/framework/win32_thread_members.cpp
    game/framework/win32_thread_members_tests.cpp
    game/framework/winmain.cpp
    game/framework/protect_cd.cpp
    game/framework/win32_timer.cpp
    game/framework/win32_cdaudio_window.cpp
    game/framework/win32_cdaudio_proc.cpp
    game/framework/win32_detach_module.cpp
    game/framework/main_window_input.cpp
    game/framework/win32_checksum.cpp
    game/framework/game_config_cd.cpp
    game/framework/main_window_display.cpp
    game/framework/main_window_members.cpp
    game/framework/win32_describe.cpp
    game/framework/win32_windows.cpp
    game/framework/windows_layouts.cpp
    game/framework/directx_game_app.cpp
    game/framework/win32_app_start.cpp
    game/framework/win32_app_destructors.cpp
    game/framework/win32_exception_copies.cpp
    game/framework/win32_app_constructors.cpp
    game/framework/console_command_line.cpp
    game/framework/win32_cdaudio_init.cpp
    game/net/lobby_read_text_list.cpp
    game/net/lobby_read_dword_list.cpp
    game/net/protocol_block_messages.cpp
    game/net/protocol_send_message.cpp
    game/net/protocol_open_connection.cpp
    game/net/protocol_received_ack.cpp
    game/net/protocol_receive.cpp
    game/net/lobby_udp_receive.cpp
    game/net/protocol_player_index_copy.cpp
    game/net/lobby_session_set_fields.cpp
    game/net/lobby_hide_group.cpp
    game/net/protocol_take_in_sequence.cpp
    game/net/lobby_user_description_data.cpp
    game/net/protocol_lobby_tick.cpp
    game/net/lobby_read_id_list.cpp
    game/net/lobby_invalid_message.cpp
    game/net/lobby_server_names.cpp
    game/net/lobby_chat_partner.cpp
    game/net/lobby_connection_closed.cpp
    game/framework/console_winsock_check.cpp
    game/framework/console_patch_keys.cpp
    game/framework/console_main_loop.cpp
    game/framework/console_map_renaming.cpp
    game/framework/console_mission_cd.cpp
    game/framework/console_enter_state.cpp
    game/framework/console_patch_runner.cpp
    game/framework/console_config_command_line.cpp
    game/framework/console_on_start.cpp
    game/framework/console_config_read_settings.cpp
    game/ui/lobby_logon.cpp
    game/ui/dialog_small_functors.cpp
    game/ui/game_launch_team_cell.cpp
    game/ui/game_launch_race_button.cpp
)

# Stage 3 of the standalone plan (game/call.h): S3RE_CALL sites call our
# replacements directly instead of the original addresses. Off for the
# injected build (tests and the emulator rely on calls by address). The
# x86-direct preset turns it on and makes one ordinary program of it,
# s3re.exe, with the host's main (src/host) linked in.
option(S3RE_DIRECT_CALLS "s3re.exe: our functions called directly, no S3.EXE address" OFF)
# Step 2 of docs/portable_plan.md: the direct build without Windows' headers and
# functions (src/portable has the ones the game uses). So far the simulation
# alone, built with clang (tools/build_clang.py --portable).
option(S3RE_PORTABLE "s3re.exe: src/portable instead of Windows' headers" OFF)
if(S3RE_PORTABLE)
    list(FILTER S3RE_SOURCES EXCLUDE REGEX "(_tests\\.cpp|\\.asm|\\.def)$")
    list(FILTER S3RE_SOURCES EXCLUDE REGEX "^test/")
    # Only for Windows, the injected build or checks with a window; what others
    # ask of them is in portable/left_out.cpp.
    list(FILTER S3RE_SOURCES EXCLUDE REGEX "^(crash_log|debug_log|dllmain|hooks|log|pristine_code|msvc6/system_c)\\.cpp$")
    list(FILTER S3RE_SOURCES EXCLUDE REGEX "^host/(game_imports|host_mode|registry_view|display_screen_windows|sound_output)\\.cpp$")
    list(FILTER S3RE_SOURCES EXCLUDE REGEX
        "^tooling/(exit_timer|fault_inject|ftp_redirect|input_inject|registry_guard|windowed)\\.cpp$")
    list(FILTER S3RE_SOURCES EXCLUDE REGEX "^(thirdparty/exception_report|game/framework/windows_layouts)\\.cpp$")
    file(GLOB portable_sources CONFIGURE_DEPENDS ../portable/*.cpp)
    # The system's functions it answers itself: portable/system/<subject>.cpp instead of
    # system/<subject>.cpp and the import table (docs/windows_free_plan.md, level 3).
    file(GLOB portable_system CONFIGURE_DEPENDS ../portable/system/*.cpp)
    foreach(file ${portable_system})
        get_filename_component(subject ${file} NAME)
        list(REMOVE_ITEM S3RE_SOURCES "system/${subject}")
    endforeach()
    list(APPEND portable_sources ${portable_system})
    # The system itself (platform/platform.h), the same for every one.
    add_library(s3re_platform STATIC ../platform/platform.h ../platform/platform_sdl.cpp
        ../platform/fonts_freetype.cpp ../platform/sharp_letters.cpp ../platform/sharp_letters.h
        ../platform/locale_standard.cpp ../platform/sockets.h ../platform/sockets.cpp)
    if(APPLE)
        target_sources(s3re_platform PRIVATE ../platform/application.h ../platform/application_mac.cpp
            ../platform/folder_dialog_sdl.cpp)
    endif()
    target_include_directories(s3re_platform PRIVATE ..)
    target_compile_definitions(s3re_platform PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(s3re_platform PUBLIC SDL3::SDL3-static freetype)
    add_executable(s3re ${S3RE_SOURCES} ${portable_sources} ../host/cd_audio.cpp ../host/cd_audio.h
        ../host/cd_audio_tracks.h)
    target_link_libraries(s3re PRIVATE s3re_platform stb_vorbis)
    target_include_directories(s3re BEFORE PRIVATE ../portable)
    target_include_directories(s3re PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/..)
    target_compile_definitions(s3re PRIVATE S3RE_DIRECT_CALLS=1 S3RE_WITH_TESTS=0 S3RE_PORTABLE=1 NOMINMAX)
    if(NOT WIN32)
        # The calling conventions and __forceinline in the game's declarations.
        target_compile_options(s3re PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/../portable/compiler_words.h)
        # As the compilers for Windows do it: memory may be read as another type, a plain char has a
        # sign (ARM), and a * b + c is rounded twice (ARM has an instruction that rounds once, which
        # would change the simulation).
        target_compile_options(s3re PRIVATE -fno-strict-aliasing -fsigned-char -ffp-contract=off)
        # The offset checks of the game's records also cover classes with bases, where the standard
        # leaves offsetof to the compiler; ours all give the right answer or the build fails.
        target_compile_options(s3re PRIVATE -Wno-invalid-offsetof)
        # Events, screen and formats, to compare with Windows' (tools/check_platform.py). Not on macOS yet.
        find_package(X11)
        if(X11_XTest_FOUND AND X11_Xfixes_FOUND)
            add_executable(platform_check ../platform/platform_check.cpp ../platform/platform_check.h
                ../platform/platform_check_input_x11.cpp)
            target_include_directories(platform_check PRIVATE ..)
            target_link_libraries(platform_check PRIVATE s3re_platform X11::X11 X11::Xtst X11::Xfixes)
        endif()
        # The results of our files, texts and settings, to compare with Windows' (tools/check_portable_system.py).
        set(portable_files ../portable/system/files.cpp ../portable/system/threads.cpp ../portable/system/clock.cpp
            ../portable/system/program.cpp ../portable/help_pages.cpp ../portable/system/languages.cpp ../portable/log.cpp)
        add_executable(portable_files_check ../platform/files_check.cpp ../portable/system_c.cpp ${portable_files})
        add_executable(portable_system_check ../platform/system_check.cpp ../platform/system_check_run.cpp
            ../portable/system/registry.cpp ../portable/system/installer_settings.cpp ${portable_files})
        add_executable(portable_sockets_check ../platform/sockets_check.cpp)
        add_executable(portable_sound_check ../platform/sound_check.cpp host/sound_mixer.cpp)
        # The messages of Windows' DirectPlay (tools/check_directplay_messages.py).
        add_executable(portable_directplay_check ../platform/directplay_messages_check.cpp host/directplay_messages.cpp)
        add_executable(portable_directplay_packets ../platform/directplay_packets.cpp host/directplay_messages.cpp)
        foreach(check portable_files_check portable_system_check portable_sockets_check portable_sound_check
                portable_directplay_check portable_directplay_packets)
            target_include_directories(${check} BEFORE PRIVATE ../portable)
            target_include_directories(${check} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/..)
            target_compile_options(${check} PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/../portable/compiler_words.h
                -fno-strict-aliasing -fsigned-char -ffp-contract=off)
            target_link_libraries(${check} PRIVATE s3re_platform)
        endforeach()
        return()
    endif()
    target_compile_options(s3re PRIVATE /utf-8 /Gw /Gy)
    target_link_options(s3re PRIVATE /MAP /OPT:REF /OPT:NOICF)

    # On Windows also the same program with Windows' own functions, s3re_windows.exe, and checks
    # that compare the two (docs/portable_plan.md, "SDL and FreeType against Windows").
    add_library(s3re_platform_windows STATIC ../platform/platform.h ../platform/platform_windows.cpp
        ../platform/fonts_windows.cpp ../platform/sockets.h ../platform/sockets.cpp)
    target_include_directories(s3re_platform_windows PRIVATE ..)
    target_compile_definitions(s3re_platform_windows PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(s3re_platform_windows PUBLIC user32 gdi32 winmm dwmapi shell32)
    add_executable(s3re_windows $<TARGET_OBJECTS:s3re>)
    target_link_libraries(s3re_windows PRIVATE s3re_platform_windows stb_vorbis)
    target_link_options(s3re_windows PRIVATE /MAP /OPT:REF /OPT:NOICF)
    # The letters of the two compared (platform/fonts_check.cpp).
    add_library(fonts_check_windows OBJECT ../platform/fonts_windows.cpp)
    target_include_directories(fonts_check_windows PRIVATE ..)
    target_compile_definitions(fonts_check_windows PRIVATE NOMINMAX OpenFont=OpenWindowsFont)
    add_executable(platform_fonts_check ../platform/fonts_check.cpp $<TARGET_OBJECTS:fonts_check_windows>)
    target_include_directories(platform_fonts_check PRIVATE ..)
    target_link_libraries(platform_fonts_check PRIVATE s3re_platform)
    # Events, screen and formats of the two compared (tools/check_platform.py).
    foreach(kind "" _windows)
        add_executable(platform_check${kind} ../platform/platform_check.cpp ../platform/platform_check.h
            ../platform/platform_check_input.cpp)
        target_include_directories(platform_check${kind} PRIVATE ..)
        target_compile_definitions(platform_check${kind} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
        target_link_libraries(platform_check${kind} PRIVATE s3re_platform${kind})
    endforeach()
    # Our text drawing against Windows' (platform/drawing_check.cpp).
    add_library(drawing_check_windows OBJECT ../platform/drawing_check_windows.cpp)
    add_executable(portable_drawing_check ../platform/drawing_check.cpp ../portable/system/drawing.cpp
        ../portable/system/drawing_texts.cpp ../portable/system/languages.cpp ../platform/check_program.cpp
        $<TARGET_OBJECTS:drawing_check_windows>)
    target_include_directories(portable_drawing_check BEFORE PRIVATE ../portable)
    target_include_directories(portable_drawing_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/..)
    target_compile_definitions(portable_drawing_check PRIVATE NOMINMAX)
    target_link_libraries(portable_drawing_check PRIVATE s3re_platform)
    add_executable(portable_drawing_check_windows $<TARGET_OBJECTS:portable_drawing_check>
        $<TARGET_OBJECTS:drawing_check_windows>)
    target_link_libraries(portable_drawing_check_windows PRIVATE s3re_platform_windows)
    # Our files against Microsoft's C library's (platform/files_check.cpp).
    add_library(files_check_microsoft OBJECT ../platform/files_check_microsoft.cpp)
    target_include_directories(files_check_microsoft PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_executable(portable_files_check ../platform/files_check.cpp ../portable/system_c.cpp
        ../portable/system/files.cpp ../portable/system/threads.cpp ../portable/system/clock.cpp
        ../portable/system/program.cpp ../portable/help_pages.cpp ../portable/system/languages.cpp ../portable/log.cpp
        $<TARGET_OBJECTS:files_check_microsoft>)
    target_include_directories(portable_files_check BEFORE PRIVATE ../portable)
    target_include_directories(portable_files_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/..)
    target_compile_definitions(portable_files_check PRIVATE NOMINMAX)
    target_link_libraries(portable_files_check PRIVATE s3re_platform)
    # The mix of the sounds, for other systems (platform/sound_check.cpp).
    add_executable(portable_sound_check ../platform/sound_check.cpp host/sound_mixer.cpp)
    target_include_directories(portable_sound_check BEFORE PRIVATE ../portable)
    target_include_directories(portable_sound_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/..)
    target_compile_definitions(portable_sound_check PRIVATE NOMINMAX)
    # The messages of Windows' DirectPlay (tools/check_directplay_messages.py).
    add_executable(portable_directplay_check ../platform/directplay_messages_check.cpp host/directplay_messages.cpp)
    target_include_directories(portable_directplay_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    # Recorded packets shown (tools/directplay_packets.py).
    add_executable(portable_directplay_packets ../platform/directplay_packets.cpp host/directplay_messages.cpp)
    target_include_directories(portable_directplay_packets PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    # What Winsock's functions answer, for other systems (platform/sockets_check.cpp).
    add_executable(portable_sockets_check ../platform/sockets_check.cpp)
    target_include_directories(portable_sockets_check PRIVATE ..)
    target_compile_definitions(portable_sockets_check PRIVATE NOMINMAX)
    target_link_libraries(portable_sockets_check PRIVATE s3re_platform)
    # Our text and registry functions against Windows' (platform/system_check.cpp).
    add_library(system_check_windows OBJECT ../platform/system_check_run.cpp ../platform/system_check_windows.cpp
        system/languages.cpp)
    target_include_directories(system_check_windows PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(system_check_windows PRIVATE NOMINMAX S3RE_CHECK_WINDOWS=1 s3re=s3re_windows)
    add_executable(portable_system_check ../platform/system_check.cpp ../platform/system_check_run.cpp
        ../portable/system/languages.cpp ../portable/system/registry.cpp ../portable/system/installer_settings.cpp ../portable/system/files.cpp
        ../portable/system/threads.cpp ../portable/system/clock.cpp ../portable/system/program.cpp ../portable/help_pages.cpp ../portable/log.cpp
        $<TARGET_OBJECTS:system_check_windows>)
    target_include_directories(portable_system_check BEFORE PRIVATE ../portable)
    target_include_directories(portable_system_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/..)
    target_compile_definitions(portable_system_check PRIVATE NOMINMAX)
    target_link_libraries(portable_system_check PRIVATE s3re_platform advapi32)
    return()
endif()
list(APPEND S3RE_SOURCES ../platform/sockets.h ../platform/sockets.cpp)
if(S3RE_DIRECT_CALLS)
    # No original code to compare with: the tests are left out. What is left
    # of them (helpers outside the S3RE_WITH_TESTS sections) is unused.
    list(FILTER S3RE_SOURCES EXCLUDE REGEX "_tests(_safeseh\\.asm|\\.cpp)$")
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
        list(FILTER S3RE_SOURCES EXCLUDE REGEX "_safeseh\\.asm$")
        # The test harness is 32-bit code (thiscall, code patches).
        list(FILTER S3RE_SOURCES EXCLUDE REGEX "^test/")
    endif()
    add_executable(s3re ${S3RE_SOURCES} ../host/host_main.cpp ../host/cd_audio.cpp ../host/cd_audio.h
        ../host/cd_audio_tracks.h ../host/cd_audio_tracks_windows.cpp)
    target_compile_definitions(s3re PRIVATE S3RE_DIRECT_CALLS=1)
    set_source_files_properties(../host/host_main.cpp PROPERTIES COMPILE_DEFINITIONS
        "UNICODE;_UNICODE;S3RE_DEFAULT_GAME_DIR=L\"${S3RE_GAME_DIR}\"")
    target_compile_options(s3re PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/wd4505>)
    target_link_libraries(s3re PRIVATE bcrypt winmm rpcrt4 stb_vorbis)
    # The options of s3re_host.exe (src/host/CMakeLists.txt says why), but
    # for the base: away from S3.EXE's range, which stays inaccessible.
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        target_link_options(s3re PRIVATE /BASE:0x10000000 /DYNAMICBASE:NO /SAFESEH:NO /MANIFESTUAC:NO)
    else()
        # 64-bit (docs/64bit_plan.md). Until every pointer kept in 32 bits is
        # found the program stays below 2 GB, where such a pointer still works.
        option(S3RE_HIGH_ADDRESSES "64-bit: allow addresses above 4 GB" OFF)
        if(S3RE_HIGH_ADDRESSES)
            target_link_options(s3re PRIVATE /MANIFESTUAC:NO)
        else()
            target_link_options(s3re PRIVATE /BASE:0x10000000 /DYNAMICBASE:NO /LARGEADDRESSAWARE:NO /MANIFESTUAC:NO)
        endif()
        # Win32::CThread::Execute catches Windows exceptions too (its
        # translator, catch (...)): the file says why.
        set_source_files_properties(game/framework/win32_thread_execute.cpp PROPERTIES COMPILE_OPTIONS /EHa)
        # Every variable by itself for the linker: with /OPT:REF a function only a
        # hook's variables name is left out (hooks.h).
        target_compile_options(s3re PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/Gw>)
        # A pointer cut to 32 bits, or made from them, is an error.
        target_compile_options(s3re PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/we4302 /we4311 /we4312 /we4244 /we4267>)
    endif()
else()
    add_library(s3re SHARED ${S3RE_SOURCES})
endif()

target_include_directories(s3re PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(s3re PRIVATE detours)
target_compile_definitions(s3re PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The test sections of the source files (`#if S3RE_WITH_TESTS`).
target_compile_definitions(s3re PRIVATE S3RE_WITH_TESTS=$<NOT:$<BOOL:${S3RE_DIRECT_CALLS}>>)
target_compile_options(s3re PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4> $<$<COMPILE_LANGUAGE:CXX>:/utf-8>
    # As meant (and as every compiler takes it): nameless structs in unions, a part's functions
    # inherited "by dominance", libpng's setjmp in a function of C++.
    $<$<COMPILE_LANGUAGE:CXX>:/wd4201> $<$<COMPILE_LANGUAGE:CXX>:/wd4250> $<$<COMPILE_LANGUAGE:CXX>:/wd4611>
    # A function that always calls itself: what an overload turns into when a
    # cleanup gives it the type of the function it forwards to.
    $<$<COMPILE_LANGUAGE:CXX>:/we4717>
    # `delete` of a class that is only declared: its destructor would not run.
    $<$<COMPILE_LANGUAGE:CXX>:/we4150>)
# The assembler file only registers a safe exception handler (SafeSEH table).
set_source_files_properties(game/framework/win32_thread_execute_safeseh.asm PROPERTIES COMPILE_OPTIONS /safeseh)
set_source_files_properties(msvc6/host_crt_eh_safeseh.asm PROPERTIES COMPILE_OPTIONS /safeseh)
set_source_files_properties(msvc6/host_crt_eh_tests_safeseh.asm PROPERTIES COMPILE_OPTIONS /safeseh)
# Symbol map next to the DLL (s3re.map), for the emulator tests in
# tools/emutest, which call our functions by name.
target_link_options(s3re PRIVATE /MAP)
# Optimized builds keep every function under its own name for the emulator
# (run.py --build Release finds our replacements by name in s3re.map):
# identical-code folding (/OPT:ICF, the linker's default with
# optimizations) would merge identical functions and keep one name, and
# /OPT:REF would drop a replacement whose only use (the counting thunk of
# its hook) inlined it.
# The direct build is not tested in the emulator and leaves its tests out:
# there /OPT:REF drops what only they used.
target_link_options(s3re PRIVATE $<$<NOT:$<CONFIG:Debug>>:/OPT:NOICF>
                    $<$<NOT:$<CONFIG:Debug>>:$<IF:$<BOOL:${S3RE_DIRECT_CALLS}>,/OPT:REF,/OPT:NOREF>>)
