#ifndef TIME_TOOLS_HPP
#define TIME_TOOLS_HPP

#include <string>

// 计算给定日期是星期几
// 返回值：0-6 分别代表 周日 到 周六
int calculateDayOfWeek(int year, int month, int day) {
    if (month < 3) {
        month += 12;
        year -= 1;
    }
    int K = year % 100;
    int J = year / 100;
    int h = day + 13 * (month + 1) / 5 + K + K / 4 + J / 4 + 5 * J;
    h = h % 7;
    // Zeller公式返回值：0-6 分别代表 周六 到 周五
    // 因此需要调整使其返回值：0-6 分别代表 周日 到 周六
    return (h + 5) % 7;
}

// 从字符串中解析日期并计算星期几
int calculateDayOfWeek(const std::string& date) {
    int year, month, day;
    sscanf(date.c_str(), "%d-%d-%d", &year, &month, &day);
    return calculateDayOfWeek(year, month, day);
}

// 计算从 0001-1-1 起的天数
int countdays(int y, int m, int d)
{
	if (m < 3)	y--, m += 12;
	return 365 * y + (y >> 2) - y / 100 + y / 400 + (153 * m - 457) / 5 + d - 306;
}

// 计算两个日期之间的天数
int calculateDaysBetween(const std::string& date1, const std::string& date2) {
    int year1, month1, day1;
    sscanf(date1.c_str(), "%d-%d-%d", &year1, &month1, &day1);
    int year2, month2, day2;
    sscanf(date2.c_str(), "%d-%d-%d", &year2, &month2, &day2);
    return countdays(year2, month2, day2) - countdays(year1, month1, day1);
}



#endif // TIME_TOOLS_HPP