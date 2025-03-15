/* 设备信息 */
CREATE TABLE machines (
    设备编号 TEXT PRIMARY KEY,
    设备名称 TEXT,
    稼动率 REAL,
    最大负荷 REAL,
    休息制度 TEXT,
    标记颜色 TEXT,
    特殊属性 INTEGER
);

/*
流转条件：
0(b00):当上一工序完成一部分时开始本工序，本工序完成一部分时开始下一工序
1(b01):当上一工序完成一部分时开始本工序，本工序完成全部时开始下一工序
2(b10):当上一工序完成全部时开始本工序，本工序完成一部分时开始下一工序
3(b11):当上一工序完成全部时开始本工序，本工序完成全部时开始下一工序

时间单位：
秒/支-任意流转条件
天-只有流转条件为3时
半天-只有流转条件为3时
*/ 
CREATE TABLE steps (
    工序名称 TEXT PRIMARY KEY,
    流转条件 INTEGER,
    时间单位 TEXT,
);

CREATE TABLE step_machs (
    工序名称 TEXT,
    设备编号 TEXT,
    FOREIGN KEY (工序名称) REFERENCES steps(工序名称),
    FOREIGN KEY (设备编号) REFERENCES machines(设备编号)
);

/* 工艺信息 */
/* 
主键：工艺名称、次序、工序编号
*/
CREATE TABLE process (
    工艺名称 TEXT,
    工艺次序 TEXT,
    工序名称 TEXT,
    PRIMARY KEY (工艺名称, 次序, 工序名称),
    FOREIGN KEY (工序名称) REFERENCES steps(工序名称)
);


/* 工单信息 */
CREATE TABLE works (
    工单号 TEXT,
    存货编号 TEXT,
    存货全名 TEXT,
    规格 TEXT,
    型号 TEXT,
    工艺名称 TEXT,
    计划数量 INTEGER,
    交货期限 TEXT,
    PRIMARY KEY (工单号, 存货编号),
    FOREIGN KEY (工艺名称) REFERENCES process(工艺名称)
);

/* 如果存在分支工序，需要指定分配策略 */
CREATE TABLE branch_policy (
    工单号 TEXT,
    存货编号 TEXT,
    工艺次序 TEXT,
    分配策略 TEXT,
    策略参数 TEXT,
    PRIMARY KEY (工单号, 工序编号, 次序)
    FOREIGN KEY (工单号, 存货编号) REFERENCES works(工单号, 存货编号)
);

/* 工序时间 */
CREATE TABLE step_time (
    工单号 TEXT,
    存货编号 TEXT,
    工序名称 TEXT,
    参数值 REAL,
    PRIMARY KEY (工单号, 存货编号, 工序名称),
    FOREIGN KEY (工单号, 存货编号) REFERENCES works(工单号, 存货编号),
    FOREIGN KEY (工序名称) REFERENCES steps(工序名称)
);


/* 锁定的计划 */
/*
主键：时间、存货编号、工单号、工序序号、设备编号
其他属性：计划数量、计划时间
*/
CREATE TABLE locked_plans {
    时间 TEXT,
    工单号 TEXT,
    存货编号 TEXT,
    工艺次序 INTEGER,
    工序名称 TEXT,
    设备编号 TEXT,
    计划数量 INTEGER,
    计划时间 REAL,
    PRIMARY KEY (计划编号, 时间序号, 存货编号, 工单号, 工序序号, 设备编号),
    FOREIGN KEY (工单号, 存货编号) REFERENCES works(工单号, 存货编号),
    FOREIGN KEY (工序名称) REFERENCES steps(工序名称),
    FOREIGN KEY (设备编号) REFERENCES machines(设备编号)
};

/* 完成情况 */
/*
主键：时间、存货编号、工单号、工序序号、设备编号
其他属性：计划数量、计划时间、完成数量
*/
CREATE TABLE finished_plans {
    时间 TEXT,
    存货编号 TEXT,
    工单号 TEXT,
    工艺次序 INTEGER,
    工序名称 TEXT,
    设备编号 TEXT,
    计划数量 INTEGER,
    计划时间 REAL,
    完成数量 INTEGER
    PRIMARY KEY (计划编号, 时间序号, 存货编号, 工单号, 工序序号, 设备编号),
    FOREIGN KEY (工单号, 存货编号) REFERENCES works(工单号, 存货编号),
    FOREIGN KEY (工序名称) REFERENCES steps(工序名称),
    FOREIGN KEY (设备编号) REFERENCES machines(设备编号)
};