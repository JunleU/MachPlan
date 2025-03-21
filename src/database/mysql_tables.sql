-- MySQL version of tables
-- 设备信息
CREATE TABLE machines (
    设备编号 VARCHAR(255) PRIMARY KEY,
    设备名称 VARCHAR(255) NOT NULL,
    稼动率 DOUBLE,
    最大负荷 DOUBLE,
    休息制度 VARCHAR(255),
    标记颜色 VARCHAR(255),
    特殊属性 INT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
-- 特殊属性说明
-- 第1位
-- 0: 无特殊属性
-- 1: 不计算负荷，当且仅当工序单位非秒
-- 第2~3位
-- 00: 白班夜班都工作
-- 01: 白班工作
-- 10: 夜班工作

-- 流转条件说明
-- 0(b00):当上一工序完成一部分时开始本工序，本工序完成一部分时开始下一工序
-- 1(b01):当上一工序完成一部分时开始本工序，本工序完成全部时开始下一工序
-- 2(b10):当上一工序完成全部时开始本工序，本工序完成一部分时开始下一工序
-- 3(b11):当上一工序完成全部时开始本工序，本工序完成全部时开始下一工序
CREATE TABLE steps (
    工序名称 VARCHAR(255) PRIMARY KEY,
    流转条件 INT NOT NULL,
    时间单位 VARCHAR(255) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE step_machs (
    工序名称 VARCHAR(255),
    设备编号 VARCHAR(255),
    PRIMARY KEY (工序名称, 设备编号),
    FOREIGN KEY (工序名称) REFERENCES steps(工序名称) ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (设备编号) REFERENCES machines(设备编号) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE process_names (
    工艺名称 VARCHAR(255) PRIMARY KEY,
    备注 VARCHAR(255)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 工艺信息 次序从0开始
CREATE TABLE process (
    工艺名称 VARCHAR(255),
    工序次序 INT,
    工序名称 VARCHAR(255),
    PRIMARY KEY (工艺名称, 工序次序, 工序名称),
    FOREIGN KEY (工艺名称) REFERENCES process_names(工艺名称) ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (工序名称) REFERENCES steps(工序名称) ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 工单信息
-- FOREIGN KEY (工艺名称) REFERENCES process(工艺名称,工序次序)
CREATE TABLE works (
    工单号 VARCHAR(255),
    存货编号 VARCHAR(255),
    存货全名 VARCHAR(255),
    规格 VARCHAR(255),
    型号 VARCHAR(255),
    工艺名称 VARCHAR(255),
    计划数量 INT,
    交货期限 VARCHAR(255),
    PRIMARY KEY (工单号, 存货编号, 工艺名称),
    FOREIGN KEY (工艺名称) REFERENCES process_names(工艺名称) ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 工单完成情况
-- 单位为秒的工序完成数量为产品件数
-- 单位非秒的工序完成数量为度过的时间单元数
CREATE TABLE work_finished (
    工单号 VARCHAR(255),
    存货编号 VARCHAR(255),
    工艺名称 VARCHAR(255),
    工序次序 INT,
    工序名称 VARCHAR(255),
    完成数量 INT,
    PRIMARY KEY (工单号, 存货编号, 工艺名称, 工序次序, 工序名称),
    FOREIGN KEY (工单号, 存货编号, 工艺名称) REFERENCES works(工单号, 存货编号, 工艺名称) ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (工艺名称, 工序次序, 工序名称) REFERENCES process(工艺名称, 工序次序, 工序名称) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 工序时间
CREATE TABLE step_time (
    工单号 VARCHAR(255),
    存货编号 VARCHAR(255),
    工艺名称 VARCHAR(255),
    工序名称 VARCHAR(255),
    参数值 INT,
    PRIMARY KEY (工单号, 存货编号, 工艺名称(50), 工序名称(50)),
    FOREIGN KEY (工单号, 存货编号, 工艺名称) REFERENCES works(工单号, 存货编号, 工艺名称) ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (工序名称) REFERENCES steps(工序名称) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 分配数量
CREATE TABLE step_assign (
    工单号 VARCHAR(255),
    存货编号 VARCHAR(255),
    工艺名称 VARCHAR(255),
    工序次序 INT,
    工序名称 VARCHAR(255),
    分配数量 INT,
    PRIMARY KEY (工单号, 存货编号, 工艺名称, 工序次序, 工序名称),
    FOREIGN KEY (工单号, 存货编号, 工艺名称) REFERENCES works(工单号, 存货编号, 工艺名称) ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (工艺名称, 工序次序, 工序名称) REFERENCES process(工艺名称, 工序次序, 工序名称) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 计划 可能出现多设备
-- 时间格式为YYYY-MM-DD-0/1，0表示白班，1表示夜班
CREATE TABLE plans (
    时间 VARCHAR(255),
    工单号 VARCHAR(255),
    存货编号 VARCHAR(255),
    工艺名称 VARCHAR(255),
    工序次序 INT,
    工序名称 VARCHAR(255),
    设备编号 VARCHAR(255),
    计划数量 INT,
    计划时长 DOUBLE,
    是否锁定 INT,
    PRIMARY KEY (时间(50), 工单号, 存货编号, 工艺名称(50), 工序次序, 设备编号(50)),
    FOREIGN KEY (工单号, 存货编号, 工艺名称) REFERENCES works(工单号, 存货编号, 工艺名称) ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (工序名称, 设备编号) REFERENCES step_machs(工序名称, 设备编号) ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (工艺名称, 工序次序, 工序名称) REFERENCES process(工艺名称, 工序次序, 工序名称) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 完成情况 暂不设置外键约束，仅作为记录
CREATE TABLE finished_plans (
    时间 VARCHAR(255),
    工单号 VARCHAR(255),
    存货编号 VARCHAR(255),
    工艺名称 VARCHAR(255),
    工序次序 INT,
    工序名称 VARCHAR(255),
    设备编号 VARCHAR(255),
    计划数量 INT,
    计划时间 DOUBLE,
    完成数量 INT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;