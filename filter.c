#define _GNU_SOURCE
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int	write_all(int fd, const char *buf, size_t len)
{
	ssize_t	written;
	size_t	total;

	total = 0;
	while (total < len)
	{
		written = write(fd, buf + total, len - total);
		if (written <= 0)
			return (-1);
		total += (size_t)written;
	}
	return (0);
}

static void	replace_pattern(char *buffer, size_t limit,
				const char *pattern, size_t pat_len)
{
	char	*search;
	size_t	remaining;
	char	*match;
	size_t	offset;
	size_t	i;

	if (pat_len == 0 || limit < pat_len)
		return ;
	search = buffer;
	remaining = limit;
	while (remaining >= pat_len)
	{
		match = memmem(search, remaining, pattern, pat_len);
		if (!match)
			break ;
		for (i = 0; i < pat_len; ++i)
			match[i] = '*';
		offset = (size_t)(match - search) + pat_len;
		search += offset;
		remaining -= offset;
	}
}

int	main(int argc, char **argv)
{
	const char	*pattern;
	size_t		pat_len;
	size_t		buffer_size;
	char		*buffer;
	size_t		tail;
	size_t		keep;

	if (argc != 2 || argv[1][0] == '\0')
		return (1);
	pattern = argv[1];
	pat_len = strlen(pattern);
	buffer_size = 4096 + pat_len;
	buffer = (char *)malloc(buffer_size);
	if (!buffer)
	{
		perror("Error");
		return (1);
	}
	keep = (pat_len > 1) ? (pat_len - 1) : 0;
	tail = 0;
	while (1)
	{
		ssize_t	read_ret;
		size_t	total;
		size_t	process_limit;

		read_ret = read(0, buffer + tail, buffer_size - tail);
		if (read_ret < 0)
		{
			perror("Error");
			free(buffer);
			return (1);
		}
		total = tail + (size_t)read_ret;
		replace_pattern(buffer, total, pattern, pat_len);
		if (read_ret == 0)
			process_limit = total;
		else if (total > keep)
			process_limit = total - keep;
		else
			process_limit = 0;
		replace_pattern(buffer, process_limit, pattern, pat_len);
		if (process_limit > 0)
		{
			if (write_all(1, buffer, process_limit) < 0)
			{
				perror("Error");
				free(buffer);
				return (1);
			}
		}
		if (read_ret == 0)
			break ;
		if (total > process_limit)
		{
			memmove(buffer, buffer + process_limit, total - process_limit);
			tail = total - process_limit;
		}
		else
			tail = 0;
	}
	free(buffer);
	return (0);
}

/*
cc -Werror -Wall -Wextra filter.c -o filter   
*/