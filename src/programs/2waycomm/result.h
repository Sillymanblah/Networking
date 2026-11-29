#pragma once
#ifndef RESULT_H
#define RESULT_H

typedef enum Result
{
	ResultBadArg = -1,
	ResultSuccess = 0,
	ResultFailure = 1,
} Result;

#endif // RESULT_H