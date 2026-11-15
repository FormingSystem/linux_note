
config CMD_NOTE_COUNTER
	bool "note_counter command"
	depends on SANDBOX && DM && MISC && CMDLINE
	help
	  Inspect and read the tutorial device through the misc interface.
	  Keep this command independent of NOTE_COUNTER for failure tests.
