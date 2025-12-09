#include "mysql_work.h"


/**
 * @brief 建库
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static int Creat_Database(MYSQL *pmysql)
{
	char sqlstr[100] = {0};
	int res, i;
	int res1 = 0;

	// 数据库新增操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "CREATE DATABASE IF NOT EXISTS ems_test;");

	if (mysql_query(pmysql, sqlstr) != 0) // 发送建库SQL指令,DB如已经存在 忽略
	{
		print_debug("ems_test mysql_query creat failure!\n");
		return -1;
	}
	else
	{
        return 0;
	}
}

/**
 * @brief 数据库处理，建表、统一插值，非正式函数，只是演示用法
 * @param[in] 无
 * @return 返回结果 =0 正常, <0 异常
 */
int Database_Maintenance()
{

    MYSQL mysql; //数据库的句柄
    INT8S sqlstrtemp[64] = {0};
    INT8S sqlstr[2048];
    MYSQL_RES *result;
    MYSQL_ROW row;

    // 初始化句柄mysql
	if (mysql_init(&mysql) == NULL) 
	{
		print_debug("mysql_init failure!\n");
		return -1;
	}

    // 初始化mysql数据库
  	if (mysql_library_init(0, NULL, NULL) != 0) 
	{
		print_debug("mysql_library_init failure!\n");
		return -2;
	}

    // 与mysql服务器建立连接
  	if (NULL == mysql_real_connect(&mysql, "127.0.0.1", "root", "qwer1234", NULL, 3306, NULL, 0)) 
    {
        print_debug("mysql_real_connect failure!\n");
		mysql_library_end();
		return -3;
    }
	
    //创建数据库DB，如果已经存在则忽略
    if(Creat_Database(&mysql) != 0)
    {
        print_debug("Creat_Database failure!\n");
        return -4;
    }

    //选择数据库ems_test
	if(mysql_select_db(&mysql, "ems_test") != 0)
    {
        print_debug("mysql_select_db failure!\n");
        return -5;
    }

    print_debug("Connect mysql success!\n");

    // 设置中文字符集
	if (mysql_set_character_set(&mysql, "utf8") != 0) 
	{
		printf("mysql_set_character_set failure!\n");
		mysql_close(&mysql);
		mysql_library_end();
		return -6;
	}

     //建立参数表parameters1，存在则忽略
    bzero_all(sqlstr);
    sprintf( sqlstr, "create table if not exists parameters1 (");
    strcat( sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT");
  
    bzero_all(sqlstrtemp);
    sprintf(sqlstrtemp, ",p_mode INT");
    strcat( sqlstr,sqlstrtemp);

    bzero_all(sqlstrtemp);
    sprintf(sqlstrtemp, ",slope_enable INT");
    strcat( sqlstr,sqlstrtemp);

    bzero_all(sqlstrtemp);
    sprintf(sqlstrtemp, ",Apparent_Limit_Enable INT");
    strcat( sqlstr,sqlstrtemp);

    bzero_all(sqlstrtemp);
    sprintf(sqlstrtemp, ",Frequency_Regulation_Enable INT");
    strcat( sqlstr,sqlstrtemp);

    strcat( sqlstr, ");");

    //print_debug("%s\n", sqlstr);

    if (mysql_query(&mysql,  sqlstr) != 0) //发送建表指令
    {
        print_debug("parameters1 table [create] failure!\n");  //建表失败
        return -7;
    } 
    else
    {
        print_debug("parameters1 table [create] successful!\n");
    }

    usleep(10*1000);


    //查找记录数量，仅保留一条
    if (mysql_query(&mysql, "SELECT COUNT(*) FROM parameters1") != 0)
     {
        print_debug("parameters1 table [select COUNT] failure!\n");  //读取失败
        return -8;
    }
    else
    {    
        result = mysql_store_result(&mysql);
        row = mysql_fetch_row(result);
        print_debug("There is %s items\n",row[0]);   //打印当前记录    
    }


    //参数表parameters1初始化插值
    if(atoi(row[0]) == 0)//没有记录，需要插入一条
    {
        bzero_all(sqlstr);
        sprintf(sqlstr, "insert into parameters1 values(null,'%04d-%02d-%02d %02d:%02d:%02d'",tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec);
        bzero_all(sqlstrtemp);
        sprintf(sqlstrtemp, ",0,0,0,0);");
        strcat(sqlstr,sqlstrtemp);


        if (mysql_query(&mysql, sqlstr) != 0) //发送插值指令
        {
            print_debug("parameters1 table [insert] failure!\n");   
            return -9;
        }
        {
            print_debug("parameters1 table [insert] successful!\n");
        }
    }
  

    //参数表parameters1更新，仅做演示用
    bzero_all(sqlstr);
    sprintf( sqlstr, "update parameters1 set Time = '%04d-%02d-%02d %02d:%02d:%02d'",tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec);

    bzero_all(sqlstrtemp);
    sprintf(sqlstrtemp, ",p_mode = 1");
    strcat( sqlstr,sqlstrtemp);

    bzero_all(sqlstrtemp);
    sprintf(sqlstrtemp, ",slope_enable = 1");
    strcat( sqlstr,sqlstrtemp);

    bzero_all(sqlstrtemp);
    sprintf(sqlstrtemp, ",Apparent_Limit_Enable = 1");
    strcat( sqlstr,sqlstrtemp);

    bzero_all(sqlstrtemp);
    sprintf(sqlstrtemp, ",Frequency_Regulation_Enable = 1");
    strcat( sqlstr,sqlstrtemp);
        
    strcat( sqlstr, " where id = 1;");

    if (mysql_query(&mysql,  sqlstr) != 0) //更新失败 
    {
        print_debug("parameters1 [update] failure !\n");
        return -10;
    }
    else
    {
        print_debug("parameters1 [update] successfully !\n");
    }

    //读取parameters1表格数据

    if (mysql_query(&mysql,  "SELECT * FROM parameters1 WHERE id = 1;") != 0) //读取失败 
    {
        print_debug("parameters1 [select] failure !\n");
        return -11;
    }
    else
    {
        print_debug("parameters1 [select] successfully !\n");


        result = mysql_store_result(&mysql);
        row = mysql_fetch_row(result);
        print_debug("%s %s %s %s %s %s %s\n",row[0],row[1],row[2],row[3],row[4],row[5],row[6]);   //打印第一条数据  
        // 1 2025-11-12 17:57:46 1 1 1


        /*********************初始化参数*****************/
       // slope_enable = atoi(row[3]);
        Apparent_Limit_Enable = atoi(row[4]);
        Frequency_Regulation_Enable = atoi(row[5]);


    }

    mysql_free_result(result);

    return 0;

}

void init_data()
{
/*********************初始化参数,最终是要从数据库读取*****************/
    Reactive_Ramp.Slope_Enable = 1;
    Reactive_Ramp.Ramp_Period = 1000.0; //无功斜率计算周期
    Reactive_Ramp.Rate_Up = 5.0;       //无功斜率上升速度
    Reactive_Ramp.Rate_Down = 5.0;     //无功斜率下降速度
    
    Reactive_ClosePI.PID_Period = 100.0;
    Reactive_ClosePI.Kp = 0.01;
    Reactive_ClosePI.Ki = 9;
    Reactive_ClosePI.Deadband = 0.01;
    Reactive_ClosePI.Limit_Max = 120.0;
    Reactive_ClosePI.Limit_Min = -120.0;

}




 