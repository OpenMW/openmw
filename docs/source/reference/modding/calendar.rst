Calendar
########

The calendar of the game world is described in a ``calendar.yaml`` file at the root of the data files. OpenMW comes with a generic calendar in ``data`` and the Morrowind calendar in ``data-mw``. Like any other data file, a ``calendar.yaml`` later in the load order replaces the earlier one as a whole, so a mod that changes the calendar ships the whole file.

The engine advances the date and the Lua calendar, ``openmw_aux.calendar``, formats dates according to it. The names of the months and the weekdays are in the ``Calendar`` localization: ``month1``, ``monthInGenitive1``, ``weekday1`` and so on, one for each month and weekday.

See `files/data-mw/calendar.yaml <https://gitlab.com/OpenMW/openmw/-/tree/master/files/data-mw/calendar.yaml>`__ for an example.

Fields
------

``months``
    The number of days in each month, in order. There are no leap years.

``daysInWeek``
    The number of days in a week.

``firstWeekday``
    The weekday, counting from 1, of the first day of the year in which ``Year`` is 0. The weekday follows from the date, so a script that changes the date changes the weekday too.
