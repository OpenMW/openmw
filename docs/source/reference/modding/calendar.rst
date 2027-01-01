Calendar
########

The calendar of the game world is described in a ``calendar.yaml`` file at the root of the data files. OpenMW comes with a generic calendar in ``data`` and the Morrowind calendar in ``data-mw``. Like any other data file, a ``calendar.yaml`` later in the load order replaces the earlier one as a whole, so a mod that changes the calendar ships the whole file. If a required field is missing or has the wrong type, the game does not start and the log says what to fix.

The engine advances the date and the Lua calendar, ``openmw_aux.calendar``, formats dates according to it. The names of the months and the weekdays are in the ``Calendar`` localization: ``month1``, ``monthInGenitive1``, ``weekday1`` and so on, one for each month and weekday.

See `files/data-mw/calendar.yaml <https://gitlab.com/OpenMW/openmw/-/tree/master/files/data-mw/calendar.yaml>`__ for an example.

Fields
------

``months``
    The number of days in each month, in order. There are no leap years.

``daysInWeek``
    The number of days in a week.

``eras``
    Optional eras in order, each with a ``name`` and its first and last ``years`` by the era's own numbering. ``.inf`` marks an open start of the first era or an open end of the last one, and an era whose first year is larger than the last one counts down, like BC:

    ::

        eras:
          - { name: ME, years: [.inf, 1] }
          - { name: 1E, years: [0, 2920] }
          - { name: 2E, years: [1, 896] }
          - { name: 3E, years: [0, 433] }
          - { name: 4E, years: [1, .inf] }
        currentEra: 3E

    The names shown to the player are ``era<name>`` in the ``Calendar`` localization, and ``eraYearFormat`` puts an era and a year together.

``currentEra``
    The era in which the ``Year`` global variable counts: ``Year`` 427 is 3E 427. It must count up; the other eras are placed around it by their lengths. Required if there are eras.

``firstWeekday``
    The weekday, counting from 1, of the first day of the year in which ``Year`` is 0. The weekday follows from the date, so a script that changes the date changes the weekday too.

``variables``
    The parts of the time and the global variables that show them: ``hour``, ``dayCounter``, ``day``, ``month``, ``year`` and ``timeScale``. Each part needs a ``default`` and may have a ``name``:

    ::

        variables:
          hour: { name: GameHour, default: 0 }
          dayCounter: { name: DaysPassed, default: 1 }
          day: { name: Day, default: 1 }
          month: { name: Month, default: 1 }
          year: { name: Year, default: 1 }
          timeScale: { name: TimeScale, default: 30 }

    The engine keeps the time itself and writes it to the named variables. A script that writes the hour moves the game time; one that writes the day counter or the date only changes what they show.

    ``default`` is the value a new game starts from if the part has no ``name`` or the content does not declare the variable. Values are as mwscript sees them, so ``month`` counts from 0.

    A part without a ``name`` is not shown in any variable, so a game that has no time variables leaves all the names out.
