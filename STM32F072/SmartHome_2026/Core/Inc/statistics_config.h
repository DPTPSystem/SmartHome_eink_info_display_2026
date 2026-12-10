#ifndef STATISTICS_CONFIG_H
#define STATISTICS_CONFIG_H

#define STATISTICS_OFF  1
#define STATISTICS_DEMO 2
#define STATISTICS_LIVE 3

/* OFF: kikapcsolva; DEMO: tesztadatok, Flash-iras nelkul; LIVE: valos adatok es mentes. */
#ifndef STATISTICS_MODE
#define STATISTICS_MODE STATISTICS_DEMO
#endif

#if (STATISTICS_MODE != STATISTICS_OFF) && \
    (STATISTICS_MODE != STATISTICS_DEMO) && \
    (STATISTICS_MODE != STATISTICS_LIVE)
#error "Invalid STATISTICS_MODE"
#endif

#endif
