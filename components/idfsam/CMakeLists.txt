idf_component_register(SRCS
                    "idfsam.c"
                    "audio_player.c"
                    "sam/reciter.c"
                    "sam/render.c"
                    "sam/sam.c"
                    "sam/debug.c"
                    INCLUDE_DIRS "." "include" "sam"
                    EMBED_FILES "audio.pcm"
                    REQUIRES esp_driver_gpio esp_driver_dac)
