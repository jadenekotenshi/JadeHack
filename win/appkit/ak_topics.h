/*
 * ak_topics.h -- the topics of the help window and the data files they are in.
 * Included by appkit_help.m and nextstep/nx_panels.m.
 */
#ifndef AK_TOPICS_H
#define AK_TOPICS_H

#define NTOPICS 9

/* title, data file */
static const char *topic_title[NTOPICS] = {
    "The Guidebook", "What JadeHack adds", "README", "Commands (the ? menu)",
    "Command help", "Option help", "Game help", "History of the game", "License"
};
static const char *topic_file[NTOPICS] = {
    "guidebk", "newfeat", "readme", "hh", "cmdhelp", "opthelp", "help", "history", "license"
};
/* the topics written in Markdown, which are shown formatted */
static const int topic_md[NTOPICS] = { 0, 1, 0, 0, 0, 0, 0, 0, 0 };

#endif
