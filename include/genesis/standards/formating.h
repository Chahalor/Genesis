/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   formating.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nduvoid <nduvoid@student.42mulhouse.fr>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/04/04 10:16:49 by nduvoid           #+#    #+#             */
/*   Updated: 2026/11/17 08:43:57 by nduvoid          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef GENESIS_STANDARDS_FORMATING_H
# define GENESIS_STANDARDS_FORMATING_H

# pragma once

// colors

# define GENESIS_BLACK			"\033[30m"
# define GENESIS_GREY			"\033[90m"
# define GENESIS_GRAY			GENESIS_GREY
# define GENESIS_RED			"\033[31m"
# define GENESIS_GREEN			"\033[32m"
# define GENESIS_YELLOW			"\033[33m"
# define GENESIS_BLUE			"\033[34m"
# define GENESIS_MAGENTA		"\033[35m"
# define GENESIS_CYAN			"\033[36m"
# define GENESIS_WHITE			"\033[37m"

# define GENESIS_BRIGHT_BLACK	"\033[90m"
# define GENESIS_BRIGHT_RED		"\033[91m"
# define GENESIS_BRIGHT_GREEN	"\033[92m"
# define GENESIS_BRIGHT_YELLOW	"\033[93m"
# define GENESIS_BRIGHT_BLUE	"\033[94m"
# define GENESIS_BRIGHT_MAGENTA	"\033[95m"
# define GENESIS_BRIGHT_CYAN	"\033[96m"
# define GENESIS_BRIGHT_WHITE	"\033[97m"

# define GENESIS_ORANGE			"\033[38;2;255;165;0m"
# define GENESIS_PINK			"\033[38;2;255;105;180m"
# define GENESIS_PURPLE			"\033[38;2;128;0;128m"
# define GENESIS_VIOLET			"\033[38;2;138;43;226m"
# define GENESIS_BROWN			"\033[38;2;139;69;19m"
# define GENESIS_GOLD			"\033[38;2;255;215;0m"
# define GENESIS_SILVER			"\033[38;2;192;192;192m"
# define GENESIS_BEIGE			"\033[38;2;245;245;220m"
# define GENESIS_CORAL			"\033[38;2;255;127;80m"
# define GENESIS_SALMON			"\033[38;2;250;128;114m"
# define GENESIS_LIME			"\033[38;2;50;205;50m"
# define GENESIS_OLIVE			"\033[38;2;128;128;0m"
# define GENESIS_TEAL			"\033[38;2;0;128;128m"
# define GENESIS_TURQUOISE		"\033[38;2;64;224;208m"
# define GENESIS_AQUA			"\033[38;2;0;255;255m"
# define GENESIS_NAVY			"\033[38;2;0;0;128m"
# define GENESIS_INDIGO			"\033[38;2;75;0;130m"
# define GENESIS_MAROON			"\033[38;2;128;0;0m"
# define GENESIS_CRIMSON		"\033[38;2;220;20;60m"
# define GENESIS_KHAKI			"\033[38;2;240;230;140m"

// formatting

# define GENESIS_RESET			"\033[0m"
# define GENESIS_BOLD			"\033[1m"
# define GENESIS_FAINT			"\033[2m"
# define GENESIS_ITALIC			"\033[3m"
# define GENESIS_UNDERLINE		"\033[4m"
# define GENESIS_BLINK			"\033[5m"
# define GENESIS_REVERSE		"\033[6m"
# define GENESIS_REVERSED		"\033[7m"
# define GENESIS_HIDDEN			"\033[8m"
# define GENESIS_STRIKETHROUGH	"\033[9m"

// background colors
//...

// cmd management

# define GENESIS_FULL_CLEAN		"\033[H\033[2J\033[3J"
# define GENESIS_CLEAR_SCREEN	"\033[2J\033[1;1H"
# define GENESIS_CURSOR_UP		"\033[1A"
# define GENESIS_CURSOR_DOWN	"\033[1B"
# define GENESIS_CURSOR_LEFT	"\033[1D"
# define GENESIS_CURSOR_RIGHT	"\033[1C"
# define GENESIS_CURSOR_HOME	"\033[H"

// string

// # define ERROR	RED "Error: " RESET
# define GENESIS_USAGE	"Usage: "
/* "└──", "├──", "│" */
// ─ │ ┌ ┐ └ ┘ ├ ┤ ┬ ┴ ┼

# ifndef GENESIS_HEADER
#  define GENESIS_HEADER	"BIG FAT HEADER\n"
# endif


#endif	/* GENESIS_STANDARDS_FORMATING_H */