import {fail, warn, message, markdown, danger} from 'danger'

const fs = require('fs');

async function mrRule() {
    markdown(" [点击链接查看MR规范](https://alidocs.dingtalk.com/i/nodes/QG53mjyd80RQ96R5UDpy1Q4YV6zbX04v)")
}

/**
 * 检查标题
 * @param {*} title 
 */
async function validateTitle(title) {
  const reTBNumber = /#([A-Za-z]+-\d+|无TB)/;
  const match = title.match(reTBNumber);
  if (!match) {
    fail('标题未包含 TB 任务编号 #xx-12 或 #无TB');
  }
}

/**
 * 检查描述
 * @param {*} description 
 */
async function validateDescription(description) {
  // 如果描述包含 无userlog 则返回
  if (description.includes('无userlog')) {
    return;
  }

  if (!description.includes('[userlog]')) {
    fail('描述未包含 [userlog]');
  }
  if (!description.includes('[testcase]')) {
    fail('描述未包含 [testcase]');
  }
  
  // 正则检查是否符合[userlog]xxx[testcase]xxx,xxx的格式
  const reUserLog = /\[userlog\][\s\S]*\[testcase\][\s\S]*/;
  const match = description.match(reUserLog);
  if (!match) {
    fail('userlog描述格式不正确');
  }
  
}

/**
 * 检查 Reviewer
 * @param {*} reviewers 
 */
async function validateReviewers(reviewers) {
  if (reviewers.length == 0) {
    fail('未设置 Reviewer');
  // } else{
  //   // 付费版本接口
  //   if (danger.gitlab.mr.approvals.approved_by.length === 0) {
  //       fail("无人员approve")
  //   }
  }
}

/**
 * 检查变更数量
 */
async function validateFileSize() {
    if (danger.gitlab.mr.changes_count > 1000) {
        const changes_count = danger.gitlab.mr.changes_count
        warn(`变更代码太多 ${changes_count}，建议拆分成多个MR`)
    }
}

/**
 * 检查sonar_preview pipeline是否成功
 */
async function validateSonarPreview() {
    // FIXME:有bug，有的时候获取到的是自己的pipeline，导致等待超时
    // const sonarPreview = danger.gitlab.mr.pipelines.find(pipeline => pipeline.name === 'sonar_preview')
    const status = danger.gitlab.mr.pipeline.status;
    // 如果状态是running或者pending,就等待,超时5分钟
    if (status === 'running' || status === 'pending') {
        await new Promise(resolve => setTimeout(resolve, 1000 * 60 * 5))
    }
    if (status !== 'success') {
        warn(`流水线状态异常 ${status}`)
    }
}

async function run() {
    mrRule();
    if (danger.gitlab) {
        const { title, description, reviewers } = danger.gitlab.mr;
        await validateTitle(title);
        await validateDescription(description);
        await validateReviewers(reviewers);
        await validateFileSize();
        // await validateSonarPreview();
    }
    // TODO:如果没有fail项目，则输出检查通过
    // if (danger.results.fails.length === 0) {
    //     message(`:tada: 检查通过`)
    // }
}

run();
